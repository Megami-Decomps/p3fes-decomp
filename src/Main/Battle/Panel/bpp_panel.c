#include "Main/Battle/Panel/bp_tex.h"
#include "Main/Battle/Cmd/bp_res.h"
#include "Main/Battle/Panel/bpp_panel.h"
#include "include_asm.h"
#include "Event/mt_evtMiscTwinTypes.h"
#include "Kosaka/k_assert.h"
#include "Kernel/Kwln/kwln.h"
#include "rw/rwcore.h"
#include "rw/rprandom.h"
#include "libm.h"
#include "libc.h"
#include "Main/Battle/Data/datUnit.h"
#include "Main/g_data.h"

void bppPanelAnimateParameterLayout(BppPanelWork* work);
void bppPanelSetDigits(BppDigit* digits, u32 value);
void bppPanelSetGaugeFill(BppGaugeQuad* quad, BpTexFrameData* frame, f32 scale);
u32 bppPanelGetConditionFrame(u32 command);
void bppPanelLayoutDigits(BppDigit* digits, u32 value, const f32* origin);


extern s32 sprintf(char* buffer, const char* format, ...);
void bppPanelBuildParameterLayout(BppPanelWork* work);




/* Initialise a party member's status panel (quads, origin 100,100, party id).
 * Flags = 0, originX = originY = 100, partyId = the pc id, portrait frames of bpResGetPartyTexture(pcId) set into
 * frameQuad[], condition/HP/SP quads. */
// FUN_0022c720
void bppPanelInit(BppPanelWork* object, u32 pcId)
{
    void*table;
    void*resource;

    object->flags = 0;
    table = bpResGetTexture(3);
    object->originX = 100.0f;
    object->originY = 100.0f;
    object->partyId = (u16)pcId;
    resource = bpResGetPartyTexture(pcId);
    bpTexSetQuadFrame(object->frameQuad[0].vertex,
                 bpTexGetFrame(resource, 0));
    resource = bpTexGetFrame(resource, 1);
    bpTexSetQuadFrame(object->frameQuad[1].vertex, resource);
    bpTexSetQuadFrame(object->frameQuad[2].vertex, resource);
    bpTexSetQuadFrame(object->frameQuad[3].vertex, resource);
    bpTexSetQuadFrame(object->frameQuad[4].vertex, resource);
    resource = bpTexGetFrame(table, 0xa);
    bpTexSetQuadFrame(object->meterQuad.vertex, resource);
    bpTexSetQuadFrame(object->meterShadeQuad.vertex, resource);
    object->primaryAnimation = 0;
    object->secondaryAnimation = 0;
    object->flags |= BPP_PANEL_FLAG_INITIALIZED;
}

// FUN_0022C850
void bppPanelDestroy(BppPanelWork* object)
{
    K_ASSERT((object->flags & 1) != 0, 0x1b3);
    object->flags = 0;
}

extern const f32 gBppPanelPopOffsetHead[11];
extern const f32 gBppPanelPopOffsetTail[17];
extern const u8 gBppPanelLayoutColors[11][3];
extern const u8 gBppPanelCommandColors[5][3];

/* Quadratic ease-out: amount * t * (2 - t). */
static inline f32 bppPanelEaseOut(f32 amount, f32 t)
{
    return amount * 2.0f * t - t * (amount * t);
}

// FUN_0022C8A0
void bppPanelUpdateLayout(BppPanelWork* work)
{
    f32 posX;
    f32 posY;
    f32 ax;
    f32 ay;
    f32 bx;
    f32 by;
    f32 frameAX;
    f32 frameAY;
    f32 frameBX;
    f32 frameBY;
    f32 t;
    f32 mag;
    f32 offY;
    f32 digitX;
    f32 digitY;
    /* colour channel values are variables: retail converts them to u8 at run time (22 conversions), constants would have folded */
    f32 red;
    f32 green;
    f32 blue;
    f32 alpha;
    BpTexGeometry rect;
    BppColor color;
    BppColor colorA;
    BppColor colorB;
    BppColor colorC;
    BpTexFrameData* frame;
    BppDigit* digits;
    void* table3;
    void* table5;
    void* party;
    s32 i;
    s32 colorIndex;

    K_ASSERT((work->flags & 1) != 0, 0x1cd);
    table3 = bpResGetTexture(3);
    table5 = bpResGetTexture(5);
    party = bpResGetPartyTexture(work->partyId);
    if ((work->flags & BPP_PANEL_FLAG_DAMAGE_FLASH) != 0)
    {
        if (work->damageFlashTimer < 0x10)
        {
            work->damageFlashTimer++;
        }
        else
        {
            work->flags &= ~BPP_PANEL_FLAG_DAMAGE_FLASH;
        }
    }
    if ((work->flags & BPP_PANEL_FLAG_DETAIL_ACTIVE) != 0)
    {
        if (work->detailTimer < 8)
        {
            work->detailTimer++;
        }
        else
        {
            work->flags &= ~BPP_PANEL_FLAG_DETAIL_ACTIVE;
        }
    }
    else if ((work->flags & BPP_PANEL_FLAG_DETAIL_CLOSING) != 0)
    {
        if (work->detailTimer < 8)
        {
            work->detailTimer++;
        }
        else
        {
            work->flags &= ~BPP_PANEL_FLAG_DETAIL_CLOSING;
        }
    }
    if ((~work->flags & BPP_PANEL_FLAG_STATUS_REFRESH) != 0 && (work->flags & BPP_PANEL_FLAG_STATUS_REFRESH_PENDING) != 0)
    {
        if (work->refreshTimer < 0x14)
        {
            work->refreshTimer++;
        }
        else
        {
            work->flags &= ~BPP_PANEL_FLAG_STATUS_REFRESH_PENDING;
        }
    }
    if ((work->flags & BPP_PANEL_FLAG_VISIBLE) != 0)
    {
        if ((work->flags & BPP_PANEL_FLAG_DETAIL_ACTIVE) != 0)
        {
            t = (f32)work->detailTimer / 8.0f;
            work->slideX = bppPanelEaseOut(-30.0f, t);
            work->slideY = 0.0f;
        }
        else
        {
            work->slideX = -30.0f;
            work->slideY = 0.0f;
        }
    }
    else if ((work->flags & BPP_PANEL_FLAG_DETAIL_CLOSING) != 0)
    {
        t = (f32)work->detailTimer / 8.0f * work->secondaryAnimation;
        work->slideX = bppPanelEaseOut(30.0f, t) - 30.0f;
        work->slideY = 0.0f;
    }
    else
    {
        work->slideX = 0.0f;
        work->slideY = 0.0f;
    }
    t = 1.0f - bppPanelEaseOut(1.0f, work->primaryAnimation);
    work->growX = 180.0f * t;
    work->growY = -80.0f * t;
    posX = work->growX + (work->originX + work->slideX);
    posY = work->growY + (work->originY + work->slideY);
    if ((work->flags & BPP_PANEL_FLAG_DAMAGE_FLASH) != 0 && work->damageFlashTimer < 0xb)
    {
        mag = gBppPanelPopOffsetHead[work->damageFlashTimer];
        ax = mag * cosf(0.34906587f);
        ay = -mag * sinf(0.34906587f);
        mag = gBppPanelPopOffsetTail[work->damageFlashTimer];
        bx = mag * cosf(0.34906587f);
        offY = -mag * sinf(0.34906587f);
    }
    else
    {
        ax = 0.0f;
        ay = 0.0f;
        if ((work->flags & BPP_PANEL_FLAG_DAMAGE_FLASH) != 0)
        {
            K_ASSERT(work->damageFlashTimer - 1 < 0x10, 0x233);
            mag = gBppPanelPopOffsetTail[work->damageFlashTimer];
            bx = mag * cosf(0.34906587f);
            offY = -mag * sinf(0.34906587f);
        }
        else
        {
            bx = ax;
            offY = ax;
        }
    }
    frameAX = posX + ax;
    frameAY = posY + ay;
    frameBX = posX + bx;
    frameBY = posY + offY;
    /* first colour */
    if ((work->flags & BPP_PANEL_FLAG_DRAW_PARAMETER_LAYOUT) != 0 && work->badStatusLayout == BPP_BADSTATUS_LAYOUT_DEAD)
    {
        color.rgba[0] = 0xff;
        color.rgba[1] = 0xe1;
        color.rgba[2] = 0xb9;
        color.rgba[3] = 0xff;
    }
    else if ((work->flags & BPP_PANEL_FLAG_DAMAGE_FLASH) != 0 && work->damageFlashTimer < 0xb)
    {
        red = 50.0f;
        green = 0.0f;
        blue = 0.0f;
        color.rgba[0] = (u8)red;
        color.rgba[1] = (u8)green;
        color.rgba[2] = (u8)blue;
        color.rgba[3] = 0xff;
    }
    else if ((work->flags & BPP_PANEL_FLAG_DAMAGE_FLASH) != 0)
    {
        f32 blend = 1.0f - (f32)(work->damageFlashTimer - 10) / 6.0f;

        color.rgba[0] = (u8)(255.0f + -205.0f * blend);
        color.rgba[1] = (u8)(255.0f + -255.0f * blend);
        color.rgba[2] = (u8)(255.0f + -255.0f * blend);
        color.rgba[3] = 0xff;
    }
    else if ((work->flags & BPP_PANEL_FLAG_STATUS_REFRESH) != 0)
    {
        color.rgba[0] = 0xff;
        color.rgba[1] = 0x8c;
        color.rgba[2] = 0x46;
        color.rgba[3] = 0xff;
    }
    else if ((work->flags & BPP_PANEL_FLAG_STATUS_REFRESH_PENDING) != 0)
    {
        f32 blend = (f32)work->refreshTimer / 20.0f;

        color.rgba[0] = 0xff;
        blend = 1.0f - blend;
        color.rgba[1] = (u8)(255.0f + -115.0f * blend);
        color.rgba[2] = (u8)(255.0f + -185.0f * blend);
        color.rgba[3] = 0xff;
    }
    else
    {
        color.rgba[0] = 0xff;
        color.rgba[1] = 0xff;
        color.rgba[2] = 0xff;
        color.rgba[3] = 0xff;
    }
    colorA = color;
    /* second colour */
    if ((work->flags & BPP_PANEL_FLAG_STATUS_REFRESH) != 0)
    {
        color.rgba[0] = 0xff;
        color.rgba[1] = 0x8c;
        color.rgba[2] = 0x46;
        color.rgba[3] = 0xff;
    }
    else if ((work->flags & BPP_PANEL_FLAG_DRAW_PARAMETER_LAYOUT) == 0 || work->badStatusLayout != BPP_BADSTATUS_LAYOUT_DEAD)
    {
        if ((work->flags & BPP_PANEL_FLAG_DAMAGE_FLASH) != 0 && work->damageFlashTimer < 0xb)
        {
            red = 50.0f;
            green = 0.0f;
            blue = 0.0f;
            color.rgba[0] = (u8)red;
            color.rgba[1] = (u8)green;
            color.rgba[2] = (u8)blue;
            color.rgba[3] = 0xff;
        }
        else if ((work->flags & BPP_PANEL_FLAG_DAMAGE_FLASH) != 0)
        {
            color.rgba[0] = 0x32;
            color.rgba[1] = 0;
            color.rgba[2] = 0;
            color.rgba[3] = 0xff;
        }
        else
        {
            color.rgba[0] = 0xff;
            color.rgba[1] = 0xff;
            color.rgba[2] = 0xff;
            color.rgba[3] = 0xff;
        }
    }
    colorB = color;
    /* third colour */
    if ((work->flags & BPP_PANEL_FLAG_DAMAGE_FLASH) != 0 && work->damageFlashTimer < 0xb)
    {
        red = 200.0f;
        green = 0.0f;
        blue = 0.0f;
        alpha = 255.0f;
        color.rgba[0] = (u8)red;
        color.rgba[1] = (u8)green;
        color.rgba[2] = (u8)blue;
        color.rgba[3] = (u8)alpha;
    }
    else if ((work->flags & BPP_PANEL_FLAG_DAMAGE_FLASH) != 0)
    {
        f32 blend = 1.0f - (f32)(work->damageFlashTimer - 10) / 6.0f;

        color.rgba[0] = (u8)(255.0f + -55.0f * blend);
        color.rgba[1] = (u8)(255.0f + -255.0f * blend);
        color.rgba[2] = (u8)(255.0f + -255.0f * blend);
        color.rgba[3] = (u8)(255.0f * blend);
    }
    else if ((work->flags & BPP_PANEL_FLAG_STATUS_REFRESH) != 0)
    {
        color.rgba[0] = 0xff;
        color.rgba[1] = 0xbe;
        color.rgba[2] = 0x82;
        color.rgba[3] = 0xff;
    }
    else if ((work->flags & BPP_PANEL_FLAG_STATUS_REFRESH_PENDING) != 0)
    {
        f32 blend = (f32)work->refreshTimer / 20.0f;

        color.rgba[0] = 0xff;
        blend = 1.0f - blend;
        color.rgba[1] = (u8)(255.0f + -65.0f * blend);
        color.rgba[2] = (u8)(255.0f + -125.0f * blend);
        color.rgba[3] = (u8)(255.0f * blend);
    }
    else
    {
        color.rgba[0] = 0xff;
        color.rgba[1] = 0xff;
        color.rgba[2] = 0xff;
        color.rgba[3] = 0xff;
    }
    colorC = color;
    frame = bpTexGetFrame(party, 0);
    rect[0] = 30.0f + frameAX;
    rect[1] = 15.0f + frameAY;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(work->frameQuad[0].vertex, rect);
    if ((work->flags & BPP_PANEL_FLAG_DRAW_PARAMETER_LAYOUT) != 0)
    {
        color.rgba[0] = gBppPanelLayoutColors[work->badStatusLayout][0];
        color.rgba[1] = gBppPanelLayoutColors[work->badStatusLayout][1];
        color.rgba[2] = gBppPanelLayoutColors[work->badStatusLayout][2];
        color.rgba[3] = 0xff;
    }
    else
    {
        color.rgba[0] = 0xff;
        color.rgba[1] = 0xff;
        color.rgba[2] = 0xff;
        color.rgba[3] = 0xff;
    }
    if ((work->flags & BPP_PANEL_FLAG_ACTION_OVERLAY) != 0)
    {
        color.rgba[3] = (u8)(color.rgba[3] * 80 / 100);
    }
    bpTexSetQuadColor(work->frameQuad[0].vertex, color.rgba);
    frame = bpTexGetFrame(party, 1);
    rect[0] = 30.0f + frameAX;
    rect[1] = 15.0f + frameAY;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(work->frameQuad[1].vertex, rect);
    bpTexSetQuadRect(work->frameQuad[2].vertex, rect);
    rect[0] = 30.0f + frameBX;
    rect[1] = 15.0f + frameBY;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(work->frameQuad[3].vertex, rect);
    bpTexSetQuadRect(work->frameQuad[4].vertex, rect);
    bpTexSetQuadColor(work->frameQuad[1].vertex, colorA.rgba);
    bpTexSetQuadColor(work->frameQuad[3].vertex, colorB.rgba);
    bpTexSetQuadColor(work->frameQuad[2].vertex, colorC.rgba);
    bpTexSetQuadColor(work->frameQuad[4].vertex, colorC.rgba);
    frame = bpTexGetFrame(table3, 10);
    rect[0] = 60.0f + posX;
    rect[1] = 79.0f + posY;
    rect[2] = (f32)frame->width;
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(work->meterQuad.vertex, rect);
    bpTexSetQuadRect(work->meterShadeQuad.vertex, rect);
    bpTexSetQuadColor(work->meterQuad.vertex, colorA.rgba);
    bpTexSetQuadColor(work->meterShadeQuad.vertex, colorC.rgba);
    t = 102.0f + posX;
    digitX = 2.0f + t;
    rect[0] = digitX;
    digitY = 72.0f + posY;
    rect[1] = digitY;
    digits = work->hpDigits;
    bppPanelLayoutDigits(digits, work->hp, rect);
    if ((work->flags & BPP_PANEL_FLAG_DRAW_PARAMETER_LAYOUT) != 0 && work->badStatusLayout == BPP_BADSTATUS_LAYOUT_DEAD)
    {
        color.rgba[0] = 0x78;
        color.rgba[1] = 0x78;
        color.rgba[2] = 0x78;
        color.rgba[3] = 0xff;
    }
    else
    {
        color.rgba[0] = 0xff;
        color.rgba[1] = 0xff;
        color.rgba[2] = 0xff;
        color.rgba[3] = 0xff;
    }
    for (i = 0; i < 3; i++)
    {
        bpTexSetQuadColor(work->hpDigits[i].vertex, color.rgba);
    }
    rect[0] = digitX;
    rect[1] = 14.0f + digitY;
    digits = work->spDigits;
    bppPanelLayoutDigits(digits, work->sp, rect);
    if ((work->flags & BPP_PANEL_FLAG_DRAW_PARAMETER_LAYOUT) != 0 && work->badStatusLayout == BPP_BADSTATUS_LAYOUT_DEAD)
    {
        color.rgba[0] = 0x78;
        color.rgba[1] = 0x78;
        color.rgba[2] = 0x78;
        color.rgba[3] = 0xff;
    }
    else
    {
        color.rgba[0] = 0xff;
        color.rgba[1] = 0xff;
        color.rgba[2] = 0xff;
        color.rgba[3] = 0xff;
    }
    for (i = 0; i < 3; i++)
    {
        bpTexSetQuadColor(work->spDigits[i].vertex, color.rgba);
    }
    frame = bpTexGetFrame(table5, 2);
    mag = 65.0f + posX;
    rect[0] = mag;
    rect[1] = 83.0f + posY;
    rect[2] = (f32)(frame->width * work->hp / work->maxHp);
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(work->hpGauge.vertex, rect);
    frame = bpTexGetFrame(table5, 3);
    rect[0] = mag;
    rect[1] = 89.0f + posY;
    rect[2] = (f32)(frame->width * work->sp / work->maxSp);
    rect[3] = (f32)frame->height;
    bpTexSetQuadRect(work->spGauge.vertex, rect);
    if ((work->flags & BPP_PANEL_FLAG_DRAW_PARAMETER_LAYOUT) != 0 && work->badStatusLayout == BPP_BADSTATUS_LAYOUT_DEAD)
    {
        color.rgba[0] = 0xd7;
        color.rgba[1] = 0xff;
        color.rgba[2] = 0x91;
        color.rgba[3] = 0xff;
    }
    else
    {
        color.rgba[0] = 0xff;
        color.rgba[1] = 0xff;
        color.rgba[2] = 0xff;
        color.rgba[3] = 0xff;
    }
    bpTexSetQuadColor(work->spGauge.vertex, color.rgba);
    if ((work->flags & BPP_PANEL_FLAG_SHOW_CONDITION) != 0)
    {
        frame = bpTexGetFrame(table3, bppPanelGetConditionFrame(work->condition));
        rect[0] = 116.0f + posX;
        rect[1] = 43.0f + posY;
        rect[2] = (f32)frame->width;
        rect[3] = (f32)frame->height;
        bpTexSetQuadRect(work->conditionQuad.vertex, rect);
        colorIndex = 0;
        if ((work->flags & BPP_PANEL_FLAG_DRAW_PARAMETER_LAYOUT) != 0 && work->badStatusLayout == BPP_BADSTATUS_LAYOUT_DEAD)
        {
            switch (work->condition)
            {
            case 0:
                K_ASSERT(0, 0x369);
                break;
            case 1:
                /* Restates the default. Retail's jump table (0x007b7770) sends command 1 to a `b` stub of its own at
                 * 0x0022de14 (entry [1], 0x007b7774), not to the end of the switch as the out-of-range test does, and
                 * the compiler only keeps such a stub for a case whose body held a statement. evtChildNodeCompFlagHolds has the same
                 * shape (docs/matching-levers.md F.10). */
                colorIndex = 0;
                break;
            case PHYSICAL_CONDITION_GREAT:
                colorIndex = 1;
                break;
            case PHYSICAL_CONDITION_TIRED:
                colorIndex = 2;
                break;
            case PHYSICAL_CONDITION_SLIGHTLY_SICK:
                colorIndex = 3;
                break;
            case PHYSICAL_CONDITION_SICK:
                colorIndex = 4;
                break;
            }
            color.rgba[0] = gBppPanelCommandColors[colorIndex][0];
            color.rgba[1] = gBppPanelCommandColors[colorIndex][1];
            color.rgba[2] = gBppPanelCommandColors[colorIndex][2];
            color.rgba[3] = 0xff;
        }
        else
        {
            color.rgba[0] = 0xff;
            color.rgba[1] = 0xff;
            color.rgba[2] = 0xff;
            color.rgba[3] = 0xff;
        }
        bpTexSetQuadColor(work->conditionQuad.vertex, color.rgba);
    }
    if ((work->flags & BPP_PANEL_FLAG_DRAW_PARAMETER_LAYOUT) != 0)
    {
        bppPanelAnimateParameterLayout(work);
    }
}

/* Draw a party member's portrait and the status layout.
 * Sets the render states, draws the party texture frame 1 (bpResGetPartyTexture(partyId): portrait) and then
 * bppPanelDrawParameterLayout. */
// FUN_0022DF10
void bppPanelRenderQuads(BppPanelWork* work)
{
    void* table3;
    void* table5;
    void* party;
    void* frame;

    K_ASSERT((work->flags & 1) != 0, 0x390);
    table3 = bpResGetTexture(3);
    table5 = bpResGetTexture(5);
    party = bpResGetPartyTexture(work->partyId);
    RwRenderStateSet(rwRENDERSTATECULLMODE, 2);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, 0);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, 0);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(bpTexGetFrame(party, 1)));
    if ((work->flags & BPP_PANEL_FLAG_DAMAGE_FLASH) != 0)
    {
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
        RwIm2DRenderTriangle(work->frameQuad[3].vertex, 4, 0, 1, 2);
        RwIm2DRenderTriangle(work->frameQuad[3].vertex, 4, 0, 2, 3);
        if (!((work->flags & BPP_PANEL_FLAG_DRAW_PARAMETER_LAYOUT) != 0 && work->badStatusLayout == BPP_BADSTATUS_LAYOUT_DEAD))
        {
            RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x71801);
            RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x48);
            RwIm2DRenderTriangle(work->frameQuad[4].vertex, 4, 0, 1, 2);
            RwIm2DRenderTriangle(work->frameQuad[4].vertex, 4, 0, 2, 3);
        }
    }
    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
    RwIm2DRenderTriangle(work->frameQuad[1].vertex, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->frameQuad[1].vertex, 4, 0, 2, 3);
    if (((work->flags & BPP_PANEL_FLAG_DAMAGE_FLASH) != 0 &&
         ((work->flags & BPP_PANEL_FLAG_DRAW_PARAMETER_LAYOUT) == 0 || work->badStatusLayout != BPP_BADSTATUS_LAYOUT_DEAD)) ||
        (work->flags & BPP_PANEL_FLAG_STATUS_REFRESH) != 0 || (work->flags & BPP_PANEL_FLAG_STATUS_REFRESH_PENDING) != 0)
    {
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x71801);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x48);
        RwIm2DRenderTriangle(work->frameQuad[2].vertex, 4, 0, 1, 2);
        RwIm2DRenderTriangle(work->frameQuad[2].vertex, 4, 0, 2, 3);
    }
    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
    frame = bpTexGetFrame(party, 0);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(frame));
    RwIm2DRenderTriangle(work->frameQuad[0].vertex, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->frameQuad[0].vertex, 4, 0, 2, 3);
    frame = bpTexGetFrame(table3, 10);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(frame));
    RwIm2DRenderTriangle(work->meterQuad.vertex, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->meterQuad.vertex, 4, 0, 2, 3);
    if (((work->flags & BPP_PANEL_FLAG_DAMAGE_FLASH) != 0 &&
         ((work->flags & BPP_PANEL_FLAG_DRAW_PARAMETER_LAYOUT) == 0 || work->badStatusLayout != BPP_BADSTATUS_LAYOUT_DEAD)) ||
        (work->flags & BPP_PANEL_FLAG_STATUS_REFRESH) != 0 || (work->flags & BPP_PANEL_FLAG_STATUS_REFRESH_PENDING) != 0)
    {
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x71801);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x48);
        RwIm2DRenderTriangle(work->meterShadeQuad.vertex, 4, 0, 1, 2);
        RwIm2DRenderTriangle(work->meterShadeQuad.vertex, 4, 0, 2, 3);
    }
    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
    frame = bpTexGetFrame(table3, 0);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(frame));
    RwIm2DRenderTriangle(work->hpDigits[0].vertex, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->hpDigits[0].vertex, 4, 0, 2, 3);
    RwIm2DRenderTriangle(work->hpDigits[1].vertex, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->hpDigits[1].vertex, 4, 0, 2, 3);
    RwIm2DRenderTriangle(work->hpDigits[2].vertex, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->hpDigits[2].vertex, 4, 0, 2, 3);
    RwIm2DRenderTriangle(work->spDigits[0].vertex, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->spDigits[0].vertex, 4, 0, 2, 3);
    RwIm2DRenderTriangle(work->spDigits[1].vertex, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->spDigits[1].vertex, 4, 0, 2, 3);
    RwIm2DRenderTriangle(work->spDigits[2].vertex, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->spDigits[2].vertex, 4, 0, 2, 3);
    frame = bpTexGetFrame(table5, 2);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(frame));
    RwIm2DRenderTriangle(work->hpGauge.vertex, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->hpGauge.vertex, 4, 0, 2, 3);
    frame = bpTexGetFrame(table5, 3);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(frame));
    RwIm2DRenderTriangle(work->spGauge.vertex, 4, 0, 1, 2);
    RwIm2DRenderTriangle(work->spGauge.vertex, 4, 0, 2, 3);
    if ((work->flags & BPP_PANEL_FLAG_SHOW_CONDITION) != 0)
    {
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(bpTexGetFrame(table3, bppPanelGetConditionFrame(work->condition))));
        RwIm2DRenderTriangle(work->conditionQuad.vertex, 4, 0, 1, 2);
        RwIm2DRenderTriangle(work->conditionQuad.vertex, 4, 0, 2, 3);
    }
    if ((work->flags & BPP_PANEL_FLAG_DRAW_PARAMETER_LAYOUT) != 0)
    {
        bppPanelDrawParameterLayout(work);
    }
}

/* Show the physical-condition icon (1..5, 0 none) of a party panel.
 * Stores the value in BppPanelWork.condition, clears flag 2 for 0 and selects the icon frame bppPanelGetConditionFrame maps from
 * 1..5. */
// FUN_0022E780
void bppPanelSetCondition(BppPanelWork* panel, u32 command)
{
    void*table;
    u32 mapped;
    u32 style;

    style = command;
    panel->condition = style;
    table = bpResGetTexture(3);
    switch (style) {
    case 0:
        panel->flags &= ~2u;
        break;
    case 1:
    case PHYSICAL_CONDITION_GREAT:
    case PHYSICAL_CONDITION_TIRED:
    case PHYSICAL_CONDITION_SLIGHTLY_SICK:
    case PHYSICAL_CONDITION_SICK:
        mapped = bppPanelGetConditionFrame(panel->condition);
        bpTexSetQuadFrame(panel->conditionQuad.vertex,
                     bpTexGetFrame(table, mapped));
        panel->flags |= BPP_PANEL_FLAG_SHOW_CONDITION;
        break;
    }
}

// FUN_0022E850
u32 bppPanelGetConditionFrame(u32 command)
{
    switch (command) {
    case 1:
        return 0xd;
    case PHYSICAL_CONDITION_GREAT:
        return 0xc;
    case PHYSICAL_CONDITION_TIRED:
        return 0xe;
    case PHYSICAL_CONDITION_SLIGHTLY_SICK:
        return 0xf;
    case PHYSICAL_CONDITION_SICK:
        return 0x10;
    default:
        K_ASSERT(0, 0x42d);
        return 0;
    }
}

// FUN_0022E900
void bppPanelSetHp(BppPanelWork* work, s32 value)
{
    BpTexFrameData* resource;
    f32 denominator;
    f32 scale;

    resource = bpTexGetFrame(bpResGetTexture(5), 2);
    work->hp = value;
    bppPanelSetDigits(work->hpDigits, value);
    denominator = (f32)work->maxHp;
    scale = (f32)value / denominator;
    bppPanelSetGaugeFill(&work->hpGauge, resource, scale);
}

// FUN_0022E9A0
void bppPanelSetSp(BppPanelWork* work, s32 value)
{
    BpTexFrameData* resource;
    f32 denominator;
    f32 scale;

    resource = bpTexGetFrame(bpResGetTexture(5), 3);
    work->sp = value;
    bppPanelSetDigits(work->spDigits, value);
    denominator = (f32)work->maxSp;
    scale = (f32)value / denominator;
    bppPanelSetGaugeFill(&work->spGauge, resource, scale);
}

// FUN_0022EA40
void bppPanelSetDigits(BppDigit* digits, u32 value)
{
    char text[0x100];
    void*table;
    s32 i;
    s32 length;

    table = bpResGetTexture(3);
    sprintf(text, "%d", value);
    length = strlen(text);
    if (length > 3) {
        K_Assert("bpp_panel.c", 0x45a);
    }
    for (i = 0; i < length; ++i) {
        void*resource;

        resource = bpTexGetFrame(table, text[length - 1 - i] - '0');
        bpTexSetQuadFrame(digits[i].vertex, resource);
    }
}

/* Lay out the digit quads of an HP/SP number.
 * sprintf('%d'), asserts at most 3 digits, positions the digit quads from the origin. */
// FUN_0022EB30
void bppPanelLayoutDigits(BppDigit* digits, u32 value, const f32* origin)
{
    f32 rect[4];
    char text[0x100];
    void*table;
    s32 i;
    s32 length;

    table = bpResGetTexture(3);
    sprintf(text, "%d", value);
    length = strlen(text);
    if (length > 3) {
        K_Assert("bpp_panel.c", 0x471);
    }
    for (i = 0; i < length; ++i) {
        BpTexFrameData* frame;

        frame = bpTexGetFrame(table, text[length - 1 - i] - '0');
        rect[0] = origin[0] + (f32)((2 - i) * 16);
        rect[1] = origin[1];
        rect[2] = (f32)frame->width;
        rect[3] = (f32)frame->height;
        bpTexSetQuadRect(digits[i].vertex, rect);
    }
    for (; length < 3; ++length) {
        rect[0] = origin[0];
        rect[1] = origin[1];
        rect[2] = 0.0f;
        rect[3] = 0.0f;
        bpTexSetQuadRect(digits[length].vertex, rect);
    }
}

/* Set the filled fraction of an HP/SP gauge quad.
 * UV rectangle of the gauge frame with u1 = u0 + scale * (u1 - u0), written to the 4 vertices. */
// FUN_0022ECB0
void bppPanelSetGaugeFill(BppGaugeQuad* quad, BpTexFrameData* frame, f32 scale)
{
    f32 values[4];
    f32 factor;

    factor = 1.0f / ((EvtRenderFrame*)kwlnGetMainCamera())->scale;
    bpTexGetFrameUv(frame, values);
    values[2] = values[0] + scale * (values[2] - values[0]);

    quad->vertex[0].u.els.u = values[0];
    quad->vertex[0].u.els.v = values[1];
    quad->vertex[0].u.els.recipZ = factor;
    quad->vertex[0].u.els.scrVertex.z = RwIm2DGetNearScreenZ();
    quad->vertex[0].u.els.color.r = (f32)(u32)frame->corners[0].red;
    quad->vertex[0].u.els.color.g = (f32)(u32)frame->corners[0].green;
    quad->vertex[0].u.els.color.b = (f32)(u32)frame->corners[0].blue;
    quad->vertex[0].u.els.color.a = (f32)(u32)frame->corners[0].alpha;
    quad->vertex[1].u.els.u = values[2];
    quad->vertex[1].u.els.v = values[1];
    quad->vertex[1].u.els.recipZ = factor;
    quad->vertex[1].u.els.scrVertex.z = RwIm2DGetNearScreenZ();
    quad->vertex[1].u.els.color.r = (f32)(u32)frame->corners[1].red;
    quad->vertex[1].u.els.color.g = (f32)(u32)frame->corners[1].green;
    quad->vertex[1].u.els.color.b = (f32)(u32)frame->corners[1].blue;
    quad->vertex[1].u.els.color.a = (f32)(u32)frame->corners[1].alpha;
    quad->vertex[2].u.els.u = values[2];
    quad->vertex[2].u.els.v = values[3];
    quad->vertex[2].u.els.recipZ = factor;
    quad->vertex[2].u.els.scrVertex.z = RwIm2DGetNearScreenZ();
    quad->vertex[2].u.els.color.r = (f32)(u32)frame->corners[2].red;
    quad->vertex[2].u.els.color.g = (f32)(u32)frame->corners[2].green;
    quad->vertex[2].u.els.color.b = (f32)(u32)frame->corners[2].blue;
    quad->vertex[2].u.els.color.a = (f32)(u32)frame->corners[2].alpha;
    quad->vertex[3].u.els.u = values[0];
    quad->vertex[3].u.els.v = values[3];
    quad->vertex[3].u.els.recipZ = factor;
    quad->vertex[3].u.els.scrVertex.z = RwIm2DGetNearScreenZ();
    quad->vertex[3].u.els.color.r = (f32)(u32)frame->corners[3].red;
    quad->vertex[3].u.els.color.g = (f32)(u32)frame->corners[3].green;
    quad->vertex[3].u.els.color.b = (f32)(u32)frame->corners[3].blue;
    quad->vertex[3].u.els.color.a = (f32)(u32)frame->corners[3].alpha;
}

/* Show the bad-status layout (ailment icons) of a party panel.
 * Maps the bad-status word to a parameter layout (layout = 8 for bit 0x80000, else by the low 20 bits) and rebuilds
 * it with bppPanelBuildParameterLayout. */
// FUN_0022F1C0
void bppPanelSetBadStatus(BppPanelWork* work, u32 event)
{
    u32 status;
    u64 code;

    status = work->flags;
    if ((status & 4) != 0) {
        work->flags = status & ~4u;
    }
    if ((event & 0x80000) != 0) {
        work->badStatusLayout = 8;
        work->flags |= BPP_PANEL_FLAG_DRAW_PARAMETER_LAYOUT;
    } else {
        code = ((u64)event << 0x2c) >> 0x2c;
        switch (code) {
        case UNIT_BADSTATUS_CHARM:
            work->badStatusLayout = 0;
            work->flags |= BPP_PANEL_FLAG_DRAW_PARAMETER_LAYOUT;
            break;
        case UNIT_BADSTATUS_DISTRESS:
            work->badStatusLayout = 1;
            work->flags |= BPP_PANEL_FLAG_DRAW_PARAMETER_LAYOUT;
            break;
        case UNIT_BADSTATUS_DIZZY:
            work->badStatusLayout = 2;
            work->flags |= BPP_PANEL_FLAG_DRAW_PARAMETER_LAYOUT;
            break;
        case UNIT_BADSTATUS_FEAR:
            work->badStatusLayout = 3;
            work->flags |= BPP_PANEL_FLAG_DRAW_PARAMETER_LAYOUT;
            break;
        case UNIT_BADSTATUS_RAGE:
            work->badStatusLayout = 4;
            work->flags |= BPP_PANEL_FLAG_DRAW_PARAMETER_LAYOUT;
            break;
        case UNIT_BADSTATUS_FREEZE:
            work->badStatusLayout = 5;
            work->flags |= BPP_PANEL_FLAG_DRAW_PARAMETER_LAYOUT;
            break;
        case UNIT_BADSTATUS_SHOCK:
            work->badStatusLayout = 6;
            work->flags |= BPP_PANEL_FLAG_DRAW_PARAMETER_LAYOUT;
            break;
        case UNIT_BADSTATUS_POISON:
            work->badStatusLayout = 7;
            work->flags |= BPP_PANEL_FLAG_DRAW_PARAMETER_LAYOUT;
            break;
        case UNIT_BADSTATUS_OVERHEAT:
            work->badStatusLayout = 10;
            work->flags |= BPP_PANEL_FLAG_DRAW_PARAMETER_LAYOUT;
            break;
        }
    }
    if ((work->flags & BPP_PANEL_FLAG_DRAW_PARAMETER_LAYOUT) != 0) {
        bppPanelBuildParameterLayout(work);
    }
}

/* measured: opt_loop_invariants on + opt_lifetimes on take bppPanelBuildParameterLayout from 153 to 74 edits against retail (neither alone). */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
// Provisional name: 'parameter layout' = the bad-status overlay's 10 layouts (kinds not named); the tree already uses the 'ParameterLayout' word in bppPanelDrawParameterLayout
// FUN_0022F3B0
void bppPanelBuildParameterLayout(BppPanelWork* work)
{
    void* frame;
    void* table;
    s32 i;
    f32 uv[4];

    table = bpResGetTexture(4);
    switch (work->badStatusLayout)
    {
    case BPP_BADSTATUS_LAYOUT_CHARM:
    {
        BppParamLayout0* layout = &work->parameter.layout0;

        frame = bpTexGetFrame(table, 0);
        for (i = 0; i < 3; i++)
        {
            bpTexSetQuadFrame(layout->quads[i].vertex, frame);
        }
        layout->timer = 0;
        break;
    }
    case BPP_BADSTATUS_LAYOUT_DISTRESS:
    {
        BppParamLayout1* layout = &work->parameter.layout1;
        BppGaugeQuad* pair;

        for (i = 0; i < 3; i++)
        {
            /* pair captured at the call and reused for the second half, as retail does */
            bpTexSetQuadFrame((pair = &layout->quads[i * 2])->vertex, bpTexGetFrame(table, 1));
            bpTexSetQuadFrame(pair[1].vertex, bpTexGetFrame(table, 2));
        }
        layout->timer = 0;
        break;
    }
    case BPP_BADSTATUS_LAYOUT_DIZZY:
    {
        BppParamLayout2* layout = &work->parameter.layout2;

        for (i = 0; i < 3; i++)
        {
            layout->kind[i] = RpRandom() % 5;
            layout->slot[i] = i;
            switch (layout->kind[i])
            {
            case 0:
                frame = bpTexGetFrame(table, 3);
                break;
            case 1:
                frame = bpTexGetFrame(table, 4);
                break;
            case 2:
                frame = bpTexGetFrame(table, 5);
                break;
            case 3:
                frame = bpTexGetFrame(table, 6);
                break;
            case 4:
                frame = bpTexGetFrame(table, 7);
                break;
            }
            bpTexSetQuadFrame(layout->quads[i].vertex, frame);
            layout->offset[i] = (i * 12) / 3;
        }
        layout->timer = 0;
        break;
    }
    case BPP_BADSTATUS_LAYOUT_FEAR:
    {
        BppParamLayout3* layout = &work->parameter.layout3;

        frame = bpTexGetFrame(table, 8);
        bpTexSetQuadFrame(layout->quads[0].vertex, frame);
        bpTexSetQuadFrame(layout->quads[1].vertex, frame);
        bpTexGetFrameUv(frame, uv);
        {
            f32 swap = uv[0];

            uv[0] = uv[2];
            uv[2] = swap;
        }
        bpTexSetQuadUvCorners(layout->quads[1].vertex, uv);
        layout->timer = RpRandom() % 30;
        for (i = 0; i < 2; i++)
        {
            layout->offset[i] = layout->timer + (i * 30) / 2;
            layout->offset[i] = layout->offset[i] % 30;
        }
        break;
    }
    case BPP_BADSTATUS_LAYOUT_RAGE:
    case BPP_BADSTATUS_LAYOUT_OVERHEAT:
    {
        BppParamLayout4* layout = &work->parameter.layout4;

        for (i = 0; i < 2; i++)
        {
            layout->kind[i] = RpRandom() & 1;
            layout->slot[i] = i;
            switch (layout->kind[i])
            {
            case 0:
                frame = bpTexGetFrame(table, 9);
                break;
            case 1:
                frame = bpTexGetFrame(table, 9);
                break;
            }
            bpTexSetQuadFrame(layout->quads[i].vertex, frame);
            layout->offset[i] = (i * 12) / 2;
        }
        layout->timer = 0;
        break;
    }
    case BPP_BADSTATUS_LAYOUT_FREEZE:
    {
        BppParamLayout5* layout = &work->parameter.layout5;

        frame = bpTexGetFrame(table, 0xb);
        bpTexSetQuadFrame(layout->quads[0].vertex, frame);
        bpTexSetQuadFrame(layout->quads[1].vertex, frame);
        frame = bpTexGetFrame(table, 0xc);
        for (i = 0; i < 3; i++)
        {
            layout->slot[i] = i;
            bpTexSetQuadFrame((&layout->quads[i] + 2)->vertex, frame);
            layout->offset[i] = (i * 40) / 3;
        }
        layout->timer = 0;
        break;
    }
    case BPP_BADSTATUS_LAYOUT_SHOCK:
    {
        BppParamLayout6* layout = &work->parameter.layout6;

        bpTexSetQuadFrame(layout->quads[0].vertex, bpTexGetFrame(table, 0xd));
        bpTexSetQuadFrame(layout->quads[1].vertex, bpTexGetFrame(table, 0xe));
        bpTexSetQuadFrame(layout->quads[2].vertex, bpTexGetFrame(table, 0xe));
        layout->shockFrame = RpRandom() % 20;
        break;
    }
    case BPP_BADSTATUS_LAYOUT_POISON:
    {
        BppParamLayout7* layout = &work->parameter.layout7;

        for (i = 0; i < 4; i++)
        {
            layout->kind[i] = RpRandom() & 1;
            layout->spin[i] = RpRandom();
            layout->flip[i] = RpRandom() & 1;
            switch (layout->kind[i])
            {
            case 0:
                frame = bpTexGetFrame(table, 0xf);
                break;
            case 1:
                frame = bpTexGetFrame(table, 0x10);
                break;
            }
            bpTexSetQuadFrame(layout->quads[i].vertex, frame);
            layout->offset[i] = (i * 40) / 4;
        }
        layout->timer = 0;
        break;
    }
    case BPP_BADSTATUS_LAYOUT_DEAD:
        bpTexSetQuadFrame(work->parameter.layout8.quads[0].vertex, bpTexGetFrame(table, 0x11));
        break;
    case 9:
        bpTexSetQuadFrame(work->parameter.layout9.quads[0].vertex, bpTexGetFrame(table, 0));
        break;
    default:
        break;
    }
}
#pragma pop

/* Tables of the parameter overlay animation (bppPanelAnimateParameterLayout). They are declared without `const`: retail reads every
 * path and key value again after each call, and MWCC keeps a value loaded from a `const` object across calls. */
/* The cubic Bezier a layout 0 spark follows: its end points and the offsets of the two inner control points. */
extern BppVec2Pair gBppPanelSparkEnds[3];
extern BppVec2Pair gBppPanelSparkHandles[3];
/* Keys of the layout 0 spark: the alpha rises until FadeInEnd and falls from FadeOutStart, the size grows from GrowStart
 * through GrowMid. */
extern f32 gBppPanelSparkFadeInEnd;
extern f32 gBppPanelSparkFadeOutStart;
extern f32 gBppPanelSparkGrowStart;
extern f32 gBppPanelSparkGrowMid;
/* Straight paths (from, to) of the moving sprites: layout 1 and 7 by sprite, layouts 2, 4/10 and 5 by slot. */
extern BppVec2Pair gBppPanelBlinkPath[3];
extern BppVec2Pair gBppPanelDriftPath[6];
extern BppVec2Pair gBppPanelFlitterPath[4];
extern BppVec2Pair gBppPanelTwinklePath[8];
extern BppVec2Pair gBppPanelSwirlPath[4];
/* Alpha ramps of the sprites (layout 1 has one per sprite of a pair). */
extern BppRampKeys gBppPanelBlinkKeys[2];
extern BppRampKeys gBppPanelKeysLayout2;
extern BppRampKeys gBppPanelKeysLayout4;
extern BppRampKeys gBppPanelKeysLayout5;
extern BppRampKeys gBppPanelKeysLayout7;

/* Piecewise ramp: 0 until riseStart, rising to 1 at riseEnd, held until fallStart, then falling to 0 at 1. */
static inline f32 bppPanelRamp(f32 t, const BppRampKeys* keys)
{
    f32 v;

    if (t < keys->riseStart)
    {
        v = 0.0f;
    }
    else if (t < keys->riseEnd)
    {
        v = (t - keys->riseStart) / (keys->riseEnd - keys->riseStart);
    }
    else if (t < keys->fallStart)
    {
        v = 1.0f;
    }
    else
    {
        v = 1.0f - (t - keys->fallStart) / (1.0f - keys->fallStart);
    }
    return v;
}

/* The difference of two coordinates. */
static inline f32 bppPanelDelta(const f32* to, const f32* from)
{
    return *to - *from;
}

/* Linear interpolation between two coordinates. */
static inline f32 bppPanelLerp(const f32* from, const f32* to, f32 t)
{
    return *from + t * (*to - *from);
}

/* Converts a fraction of a full turn to radians. Layout 6 goes through this helper (retail finishes each product
 * before the subtraction: `mul.s`, `mula.s`, `mul.s`, `mul.s`, `msub.s`); layout 3 writes the same product in place,
 * where retail fuses it with the add that follows (`adda.s`, `madd.s`). */
static inline f32 bppPanelTurns(f32 turns)
{
    return 3.1415927f * (2.0f * turns);
}

/* A coordinate moved by an offset. Retail adds the layout 6 slide-in offsets coordinate first (`add.s $f21,$f25,$f0`
 * at 0x00231ce8); a plain `ox + 5.0f` puts the constant first. */
static inline f32 bppPanelOffset(f32 value, f32 offset)
{
    return value + offset;
}

/* Rotates the point (*x, *y) about the origin. */
static inline void bppPanelRotatePoint(f32* x, f32* y, f32 angle)
{
    f32 rx = *x * cosf(angle) - *y * sinf(angle);
    f32 ry = *x * sinf(angle) + *y * cosf(angle);

    *x = rx;
    *y = ry;
}

/* Quadratic: b * t - t * (a * t). */
static inline f32 bppPanelEase(f32 a, f32 b, f32 t)
{
    return b * t - t * (a * t);
}

/* One coordinate of a cubic Bezier curve through four control points. */
static inline f32 bppPanelBezier(const f32* p0, const f32* p1, const f32* p2, const f32* p3, f32 t)
{
    f32 u = 1.0f - t;

    return *p0 * u * u * u + 3.0f * *p1 * t * u * u + 3.0f * *p2 * t * t * u + *p3 * t * t * t;
}

/* Animates the parameter overlay of the panel (the counterpart of bppPanelBuildParameterLayout and bppPanelDrawParameterLayout): steps
 * the layout's timers, re-rolls the sprites whose cycle ended and places and fades every quad around the panel position. */
/* measured: bppPanelAnimateParameterLayout is 1,064 edits against retail without opt_lifetimes on and 932 without opt_loop_invariants on,
 * 0 with both. opt_lifetimes gives every live range of a local its own register (retail's loop counters and coordinates
 * change register from loop to loop), opt_loop_invariants hoists the `66.0f + posX` anchors and the loop constants. */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
// FUN_0022FA80
void bppPanelAnimateParameterLayout(BppPanelWork* work)
{
    BppColor color;
    f32 direction[2];
    f32 size[2];
    f32 centre[2];
    BppVec2 a;
    BppVec2 b;
    BppVec2 corner[4];
    s32 i;
    s32 j;
    s32 k;
    BpTexFrameData* frame;
    void* table;
    BppGaugeQuad* pair;
    s32 candidate;
    s32 slot;
    s32 off;
    s32 phase;
    f32 posX;
    f32 t;
    f32 u;
    f32 factor;
    f32 scale;
    f32 pathX;
    f32 pathY;
    f32 cx;
    f32 cy;
    f32 aimX;
    f32 aimY;
    f32 ox;
    f32 oy;
    f32 pivotX;
    f32 pivotY;
    f32 y;
    f32 angle;
    f32 posY;

    posX = work->growX + (work->originX + work->slideX);
    posY = work->growY + (work->originY + work->slideY);
    table = bpResGetTexture(4);
    switch (work->badStatusLayout)
    {
    case BPP_BADSTATUS_LAYOUT_CHARM:
    {
        BppParamLayout0* layout = &work->parameter.layout0;

        layout->timer++;
        for (i = 0; i < 3; i++)
        {
            layout->offset[i] = layout->timer + (i * 30) / 3;
            layout->offset[i] = layout->offset[i] % 30;
        }
        color.rgba[0] = 0xff;
        color.rgba[1] = 0xff;
        color.rgba[2] = 0xff;
        color.rgba[3] = 0xff;
        for (i = 0; i < 3; i++)
        {
            t = (f32)layout->offset[i] / 30.0f;
            if (t < gBppPanelSparkFadeInEnd)
            {
                color.rgba[3] = (u8)(255.0f * t / gBppPanelSparkFadeInEnd);
            }
            else if (t < gBppPanelSparkFadeOutStart)
            {
                color.rgba[3] = 0xff;
            }
            else
            {
                color.rgba[3] = (u8)(255.0f - 255.0f * (t - gBppPanelSparkFadeOutStart) / (1.0f - gBppPanelSparkFadeOutStart));
            }
            bpTexSetQuadColor(layout->quads[i].vertex, color.rgba);
        }
        frame = bpTexGetFrame(table, 0);
        for (i = 0; i < 3; i++)
        {
            t = (f32)layout->offset[i] / 30.0f;
            if (t < gBppPanelSparkGrowStart)
            {
                scale = 1.0f;
            }
            else if (t < gBppPanelSparkFadeOutStart)
            {
                scale = 1.0f + 0.2f * (t - gBppPanelSparkGrowStart) / (gBppPanelSparkGrowMid - gBppPanelSparkGrowStart);
            }
            else
            {
                scale = 1.2f + 0.3f * (t - gBppPanelSparkGrowMid) / (1.0f - gBppPanelSparkGrowMid);
            }
            /* Each end point passes through a stack temporary (retail's sp+0xf8 and sp+0xf0) on its way to two corners. */
            a = gBppPanelSparkEnds[i].a;
            corner[0] = a;
            corner[1] = a;
            b = gBppPanelSparkEnds[i].b;
            corner[2] = b;
            corner[3] = b;
            corner[1].x += gBppPanelSparkHandles[i].a.x;
            corner[1].y += gBppPanelSparkHandles[i].a.y;
            corner[2].x += gBppPanelSparkHandles[i].b.x;
            corner[2].y += gBppPanelSparkHandles[i].b.y;
            t = (f32)layout->offset[i] / 30.0f;
            cx = bppPanelBezier(&corner[0].x, &corner[1].x, &corner[2].x, &corner[3].x, t);
            cy = bppPanelBezier(&corner[0].y, &corner[1].y, &corner[2].y, &corner[3].y, t);
            cx += 66.0f + posX;
            cy += 11.0f + posY;
            t = (f32)(layout->offset[i] + 1) / 30.0f;
            aimX = bppPanelBezier(&corner[0].x, &corner[1].x, &corner[2].x, &corner[3].x, t);
            aimY = bppPanelBezier(&corner[0].y, &corner[1].y, &corner[2].y, &corner[3].y, t);
            aimX += 66.0f + posX;
            aimY += 11.0f + posY;
            centre[0] = cx;
            centre[1] = cy;
            size[0] = frame->width * scale;
            size[1] = frame->height * scale;
            direction[0] = aimX - cx;
            direction[1] = aimY - cy;
            bpTexSetQuadRotated(layout->quads[i].vertex, centre, direction, size);
        }
        break;
    }
    case BPP_BADSTATUS_LAYOUT_DISTRESS:
    {
        BppParamLayout1* layout = &work->parameter.layout1;

        layout->timer++;
        for (i = 0; i < 3; i++)
        {
            layout->offset[i] = layout->timer + (i * 10) / 3;
            layout->offset[i] = layout->offset[i] % 10;
        }
        color.rgba[0] = 0xff;
        color.rgba[1] = 0xff;
        color.rgba[2] = 0xff;
        color.rgba[3] = 0xff;
        for (i = 0; i < 3; i++)
        {
            for (j = 0; j < 2; j++)
            {
                t = (f32)layout->offset[i] / 10.0f;
                factor = bppPanelRamp(t, &gBppPanelBlinkKeys[j]);
                if (j == 1)
                {
                    factor = 15.0f * factor / 100.0f;
                }
                color.rgba[3] = (u8)(255.0f * factor);
                bpTexSetQuadColor((&layout->quads[i * 2] + j)->vertex, color.rgba);
            }
        }
        for (i = 0; i < 3; i++)
        {
            t = (f32)(layout->offset[i] + 1) / 10.0f;
            factor = bppPanelEase(0.0f, 1.0f, t);
            pathX = bppPanelLerp(&gBppPanelBlinkPath[i].a.x, &gBppPanelBlinkPath[i].b.x, 0.95f * factor);
            pathY = bppPanelLerp(&gBppPanelBlinkPath[i].a.y, &gBppPanelBlinkPath[i].b.y, 0.95f * factor);
            cx = pathX + (66.0f + posX);
            cy = pathY + (11.0f + posY);
            frame = bpTexGetFrame(table, 1);
            /* The scale is a variable in both halves: retail multiplies by the loaded constant, 1.0f included. */
            scale = 0.75f;
            centre[0] = cx;
            centre[1] = cy;
            size[0] = frame->width * scale;
            size[1] = frame->height * scale;
            aimX = bppPanelDelta(&gBppPanelBlinkPath[i].b.x, &gBppPanelBlinkPath[i].a.x);
            aimY = bppPanelDelta(&gBppPanelBlinkPath[i].b.y, &gBppPanelBlinkPath[i].a.y);
            direction[0] = aimX * cosf(-1.2566371f) - aimY * sinf(-1.2566371f);
            direction[1] = aimX * sinf(-1.2566371f) + aimY * cosf(-1.2566371f);
            pair = &layout->quads[i * 2];
            bpTexSetQuadRotated(pair->vertex, centre, direction, size);
            t = (f32)(layout->offset[i] + 1) / 10.0f;
            if (t < gBppPanelBlinkKeys[1].riseStart)
            {
                cx = 0.0f;
                cy = 0.0f;
            }
            else
            {
                factor = bppPanelEase(5.0f, 6.0f, (t - gBppPanelBlinkKeys[1].riseStart) / (1.0f - gBppPanelBlinkKeys[1].riseStart));
                pathX = bppPanelLerp(&gBppPanelBlinkPath[i].a.x, &gBppPanelBlinkPath[i].b.x, factor);
                pathY = bppPanelLerp(&gBppPanelBlinkPath[i].a.y, &gBppPanelBlinkPath[i].b.y, factor);
                cx = pathX + (66.0f + posX);
                cy = pathY + (11.0f + posY);
            }
            frame = bpTexGetFrame(table, 2);
            scale = 1.0f;
            centre[0] = cx;
            centre[1] = cy;
            size[0] = frame->width * scale;
            size[1] = frame->height * scale;
            aimX = bppPanelDelta(&gBppPanelBlinkPath[i].b.x, &gBppPanelBlinkPath[i].a.x);
            aimY = bppPanelDelta(&gBppPanelBlinkPath[i].b.y, &gBppPanelBlinkPath[i].a.y);
            direction[0] = aimX * cosf(-1.2566371f) - aimY * sinf(-1.2566371f);
            direction[1] = aimX * sinf(-1.2566371f) + aimY * cosf(-1.2566371f);
            bpTexSetQuadRotated(pair[1].vertex, centre, direction, size);
        }
        break;
    }
    case BPP_BADSTATUS_LAYOUT_DIZZY:
    {
        BppParamLayout2* layout = &work->parameter.layout2;

        layout->timer++;
        for (i = 0; i < 3; i++)
        {
            layout->offset[i]++;
            if (layout->offset[i] >= 12)
            {
                layout->kind[i] = RpRandom() % 5;
                candidate = (s32)RpRandom() % 4;
                for (j = 0; j < 3; j++)
                {
                    for (k = 0; k < 3; k++)
                    {
                        if (i != k && layout->slot[k] == candidate)
                        {
                            candidate++;
                        }
                    }
                }
                K_ASSERT(candidate < 6, 0x6e2);
                layout->slot[i] = candidate;
                /* No default: retail branches straight to the use of `frame` (and of the corner, pivot and angle
                 * values of the other switches) for a value outside the cases. */
                switch (layout->kind[i])
                {
                case 0:
                    frame = bpTexGetFrame(table, 3);
                    break;
                case 1:
                    frame = bpTexGetFrame(table, 4);
                    break;
                case 2:
                    frame = bpTexGetFrame(table, 5);
                    break;
                case 3:
                    frame = bpTexGetFrame(table, 6);
                    break;
                case 4:
                    frame = bpTexGetFrame(table, 7);
                    break;
                }
                bpTexSetQuadFrame(layout->quads[i].vertex, frame);
                layout->offset[i] = layout->offset[i] % 12;
            }
        }
        color.rgba[0] = 0xff;
        color.rgba[1] = 0xff;
        color.rgba[2] = 0xff;
        color.rgba[3] = 0xff;
        for (i = 0; i < 3; i++)
        {
            t = (f32)layout->offset[i] / 12.0f;
            factor = bppPanelRamp(t, &gBppPanelKeysLayout2);
            /* Left over from layout 1: `j` is whatever the slot search above left (retail tests that counter's register,
             * `bne $s4,$v0` at 0x002308b4). */
            if (j == 1)
            {
                factor = 15.0f * factor / 100.0f;
            }
            color.rgba[3] = (u8)(255.0f * factor);
            bpTexSetQuadColor(layout->quads[i].vertex, color.rgba);
        }
        for (i = 0; i < 3; i++)
        {
            slot = layout->slot[i];
            t = (f32)(layout->offset[i] + 1) / 12.0f;
            factor = bppPanelEase(1.0f, 2.0f, t);
            pathX = bppPanelLerp(&gBppPanelDriftPath[slot].a.x, &gBppPanelDriftPath[slot].b.x, 0.95f * factor);
            pathY = bppPanelLerp(&gBppPanelDriftPath[slot].a.y, &gBppPanelDriftPath[slot].b.y, 0.95f * factor);
            cx = pathX + (90.0f + posX);
            cy = pathY + (40.0f + posY);
            scale = 0.5f + 0.75f * t;
            switch (layout->kind[i])
            {
            case 0:
                frame = bpTexGetFrame(table, 3);
                break;
            case 1:
                frame = bpTexGetFrame(table, 4);
                break;
            case 2:
                frame = bpTexGetFrame(table, 5);
                break;
            case 3:
                frame = bpTexGetFrame(table, 6);
                break;
            case 4:
                frame = bpTexGetFrame(table, 7);
                break;
            }
            centre[0] = cx;
            centre[1] = cy;
            size[0] = frame->width * scale;
            size[1] = frame->height * scale;
            aimX = bppPanelDelta(&gBppPanelDriftPath[slot].b.x, &gBppPanelDriftPath[slot].a.x);
            aimY = bppPanelDelta(&gBppPanelDriftPath[slot].b.y, &gBppPanelDriftPath[slot].a.y);
            direction[0] = aimX * cosf(0.0f) - aimY * sinf(0.0f);
            direction[1] = aimX * sinf(0.0f) + aimY * cosf(0.0f);
            bpTexSetQuadRotated(layout->quads[i].vertex, centre, direction, size);
        }
        break;
    }
    case BPP_BADSTATUS_LAYOUT_FEAR:
    {
        BppParamLayout3* layout = &work->parameter.layout3;

        frame = bpTexGetFrame(table, 8);
        layout->timer++;
        for (i = 0; i < 2; i++)
        {
            layout->offset[i]++;
            if (layout->offset[i] >= 30)
            {
                layout->variant[i] = RpRandom();
                layout->offset[i] = layout->offset[i] % 30;
            }
        }
        for (i = 0; i < 2; i++)
        {
            off = layout->offset[i];
            t = (f32)off / 30.0f;
            switch (i)
            {
            case 0:
                ox = 80.0f + posX;
                oy = 15.0f + posY;
                pivotX = ox;
                pivotY = oy + frame->height;
                break;
            case 1:
                ox = 40.0f + posX;
                oy = 10.0f + posY;
                pivotX = ox + frame->width;
                pivotY = oy + frame->height;
                break;
            }
            corner[0].x = ox;
            corner[0].y = oy;
            corner[1].x = ox + frame->width;
            corner[1].y = oy;
            corner[2].x = ox + frame->width;
            corner[2].y = oy + frame->height;
            corner[3].x = ox;
            corner[3].y = oy + frame->height;
            for (k = 0; k < 4; k++)
            {
                corner[k].x -= pivotX;
                corner[k].y -= pivotY;
            }
            switch (i)
            {
            case 0:
                size[0] = 0.5f + 0.5f * t;
                size[1] = 0.5f + 0.5f * t;
                break;
            case 1:
                size[0] = 0.25f + 0.25f * t;
                size[1] = 0.25f + 0.25f * t;
                break;
            }
            for (k = 0; k < 4; k++)
            {
                corner[k].x *= size[0];
                corner[k].y *= size[1];
            }
            switch (i)
            {
            case 0:
                angle = 0.0f;
                break;
            case 1:
                angle = 0.34906587f;
                break;
            }
            angle = angle + 3.1415927f * (2.0f * (40.0f * (f32)layout->variant[i] / 256.0f / 360.0f));
            angle = angle + -0.34906587f;
            for (k = 0; k < 4; k++)
            {
                bppPanelRotatePoint(&corner[k].x, &corner[k].y, angle);
            }
            for (k = 0; k < 4; k++)
            {
                corner[k].x += pivotX;
                corner[k].y += pivotY;
            }
            bpTexSetQuadCorners(layout->quads[i].vertex, &corner[0].x);
            if (off < 7)
            {
                factor = (f32)off / 7.0f;
            }
            else if (off < 20)
            {
                factor = 1.0f;
            }
            else
            {
                factor = 1.0f - (f32)(off - 20) / 10.0f;
            }
            color.rgba[0] = 0xff;
            color.rgba[1] = 0xff;
            color.rgba[2] = 0xff;
            color.rgba[3] = (u8)(255.0f * factor);
            bpTexSetQuadColor(layout->quads[i].vertex, color.rgba);
        }
        break;
    }
    case BPP_BADSTATUS_LAYOUT_RAGE:
    case BPP_BADSTATUS_LAYOUT_OVERHEAT:
    {
        BppParamLayout4* layout = &work->parameter.layout4;

        layout->timer++;
        for (i = 0; i < 2; i++)
        {
            layout->offset[i]++;
            if (layout->offset[i] >= 12)
            {
                layout->kind[i] = RpRandom() & 1;
                candidate = (s32)RpRandom() % 3;
                for (j = 0; j < 2; j++)
                {
                    for (k = 0; k < 2; k++)
                    {
                        if (i != k && layout->slot[k] == candidate)
                        {
                            candidate++;
                        }
                    }
                }
                K_ASSERT(candidate < 4, 0x7d3);
                layout->slot[i] = candidate;
                switch (layout->kind[i])
                {
                case 0:
                    frame = bpTexGetFrame(table, 9);
                    break;
                case 1:
                    frame = bpTexGetFrame(table, 10);
                    break;
                }
                bpTexSetQuadFrame(layout->quads[i].vertex, frame);
                layout->offset[i] = layout->offset[i] % 12;
            }
        }
        if (work->badStatusLayout == BPP_BADSTATUS_LAYOUT_RAGE)
        {
            color.rgba[0] = 0xff;
            color.rgba[1] = 0xff;
            color.rgba[2] = 0xff;
            color.rgba[3] = 0xff;
        }
        else
        {
            color.rgba[0] = 0x78;
            color.rgba[1] = 0x1e;
            color.rgba[2] = 0x1e;
            color.rgba[3] = 0xff;
        }
        for (i = 0; i < 2; i++)
        {
            t = (f32)layout->offset[i] / 12.0f;
            factor = bppPanelRamp(t, &gBppPanelKeysLayout4);
            color.rgba[3] = (u8)(255.0f * factor);
            bpTexSetQuadColor(layout->quads[i].vertex, color.rgba);
        }
        for (i = 0; i < 2; i++)
        {
            slot = layout->slot[i];
            if (layout->offset[i] < 8)
            {
                t = (f32)(layout->offset[i] + 1) / 8.0f;
                factor = bppPanelEase(1.0f, 2.0f, t);
                pathX = bppPanelLerp(&gBppPanelFlitterPath[slot].a.x, &gBppPanelFlitterPath[slot].b.x, 0.95f * factor);
                pathY = bppPanelLerp(&gBppPanelFlitterPath[slot].a.y, &gBppPanelFlitterPath[slot].b.y, 0.95f * factor);
                cx = pathX + (66.0f + posX);
                cy = pathY + (11.0f + posY);
            }
            else
            {
                pathX = bppPanelLerp(&gBppPanelFlitterPath[slot].a.x, &gBppPanelFlitterPath[slot].b.x, 0.95f);
                pathY = bppPanelLerp(&gBppPanelFlitterPath[slot].a.y, &gBppPanelFlitterPath[slot].b.y, 0.95f);
                cx = pathX + (66.0f + posX);
                cy = pathY + (11.0f + posY);
            }
            t = (f32)(layout->offset[i] + 1) / 12.0f;
            scale = 0.5f + 0.5f * t;
            switch (layout->kind[i])
            {
            case 0:
                frame = bpTexGetFrame(table, 9);
                break;
            case 1:
                frame = bpTexGetFrame(table, 10);
                break;
            }
            centre[0] = cx;
            centre[1] = cy;
            size[0] = frame->width * scale;
            size[1] = frame->height * scale;
            aimX = bppPanelDelta(&gBppPanelFlitterPath[slot].b.x, &gBppPanelFlitterPath[slot].a.x);
            aimY = bppPanelDelta(&gBppPanelFlitterPath[slot].b.y, &gBppPanelFlitterPath[slot].a.y);
            switch (layout->kind[i])
            {
            case 0:
                angle = -0.69813174f;
                break;
            case 1:
                angle = 0.34906587f;
                break;
            }
            direction[0] = aimX * cosf(angle) - aimY * sinf(angle);
            direction[1] = aimX * sinf(angle) + aimY * cosf(angle);
            bpTexSetQuadRotated(layout->quads[i].vertex, centre, direction, size);
        }
        break;
    }
    case BPP_BADSTATUS_LAYOUT_FREEZE:
    {
        BppParamLayout5* layout = &work->parameter.layout5;

        layout->timer++;
        frame = bpTexGetFrame(table, 0xb);
        corner[0].x = 80.0f + posX;
        corner[0].y = 19.0f + posY;
        corner[1].x = frame->width;
        corner[1].y = frame->height;
        bpTexSetQuadRect(layout->quads[0].vertex, &corner[0].x);
        bpTexSetQuadRect(layout->quads[1].vertex, &corner[0].x);
        phase = layout->timer % 40 / 2;
        if (phase == 0x10 || phase == 0x12)
        {
            factor = 1.0f;
        }
        else
        {
            factor = 0.0f;
        }
        color.rgba[0] = 0xff;
        color.rgba[1] = 0xff;
        color.rgba[2] = 0xff;
        color.rgba[3] = (u8)(30.0f * (255.0f * factor) / 100.0f);
        bpTexSetQuadColor(layout->quads[1].vertex, color.rgba);
        frame = bpTexGetFrame(table, 0xc);
        for (i = 0; i < 3; i++)
        {
            layout->offset[i]++;
            if (layout->offset[i] >= 40)
            {
                candidate = RpRandom() % 6;
                for (j = 0; j < 3; j++)
                {
                    for (k = 0; k < 3; k++)
                    {
                        if (i != k && layout->slot[k] == candidate)
                        {
                            candidate++;
                        }
                    }
                }
                K_ASSERT(candidate < 8, 0x86e);
                layout->slot[i] = candidate;
                bpTexSetQuadFrame((&layout->quads[i] + 2)->vertex, frame);
                layout->offset[i] = layout->offset[i] % 40;
            }
        }
        color.rgba[0] = 0xff;
        color.rgba[1] = 0xff;
        color.rgba[2] = 0xff;
        color.rgba[3] = 0xff;
        for (i = 0; i < 3; i++)
        {
            t = (f32)layout->offset[i] / 40.0f;
            factor = bppPanelRamp(t, &gBppPanelKeysLayout5);
            color.rgba[3] = (u8)(255.0f * factor);
            bpTexSetQuadColor((&layout->quads[i] + 2)->vertex, color.rgba);
        }
        for (i = 0; i < 3; i++)
        {
            slot = layout->slot[i];
            t = (f32)(layout->offset[i] + 1) / 40.0f;
            factor = bppPanelEase(1.0f, 2.0f, t);
            pathX = bppPanelLerp(&gBppPanelTwinklePath[slot].a.x, &gBppPanelTwinklePath[slot].b.x, 0.95f * factor);
            pathY = bppPanelLerp(&gBppPanelTwinklePath[slot].a.y, &gBppPanelTwinklePath[slot].b.y, 0.95f * factor);
            cx = pathX + (66.0f + posX);
            cy = pathY + (11.0f + posY);
            scale = 0.5f + 0.25f * t;
            frame = bpTexGetFrame(table, 0xc);
            centre[0] = cx;
            centre[1] = cy;
            size[0] = frame->width * scale;
            size[1] = frame->height * scale;
            aimX = bppPanelDelta(&gBppPanelTwinklePath[slot].b.x, &gBppPanelTwinklePath[slot].a.x);
            aimY = bppPanelDelta(&gBppPanelTwinklePath[slot].b.y, &gBppPanelTwinklePath[slot].a.y);
            direction[0] = aimX * cosf(0.0f) - aimY * sinf(0.0f);
            direction[1] = aimX * sinf(0.0f) + aimY * cosf(0.0f);
            bpTexSetQuadRotated((&layout->quads[i] + 2)->vertex, centre, direction, size);
        }
        break;
    }
    case BPP_BADSTATUS_LAYOUT_SHOCK:
    {
        BppParamLayout6* layout = &work->parameter.layout6;

        layout->shockFrame++;
        layout->shockFrame = layout->shockFrame % 20;
        /* Quad 0 (frame 0xd): eases in from an offset, swinging about its lower left corner (cx, cy). */
        frame = bpTexGetFrame(table, 0xd);
        ox = 80.0f + posX;
        oy = 13.0f + posY;
        if (layout->shockFrame < 2)
        {
            cx = bppPanelOffset(ox, 5.0f);
            y = bppPanelOffset(oy, -7.0f);
        }
        else if (layout->shockFrame < 12)
        {
            u = 1.0f - (f32)(layout->shockFrame - 2) / 10.0f;
            cx = bppPanelOffset(ox, 5.0f * u);
            y = bppPanelOffset(oy, -7.0f * u);
        }
        else
        {
            cx = ox;
            y = oy;
        }
        cy = y + frame->height;
        corner[0].x = cx;
        corner[0].y = y;
        corner[1].x = cx + frame->width;
        corner[1].y = y;
        corner[2].x = cx + frame->width;
        corner[2].y = cy;
        corner[3].x = cx;
        corner[3].y = cy;
        for (k = 0; k < 4; k++)
        {
            corner[k].x -= cx;
            corner[k].y -= cy;
        }
        if (layout->shockFrame < 2)
        {
            angle = 0.0f;
        }
        else if (layout->shockFrame < 12)
        {
            u = 1.0f - (f32)(layout->shockFrame - 2) / 10.0f;
            angle = bppPanelTurns(0.04f * u * (f32)(layout->shockFrame & 1)) - bppPanelTurns(0.01f * u);
        }
        else
        {
            angle = 0.0f;
        }
        for (k = 0; k < 4; k++)
        {
            bppPanelRotatePoint(&corner[k].x, &corner[k].y, angle);
        }
        for (k = 0; k < 4; k++)
        {
            corner[k].x += cx;
            corner[k].y += cy;
        }
        bpTexSetQuadCorners(layout->quads[0].vertex, &corner[0].x);
        if (layout->shockFrame < 2)
        {
            factor = 0.0f;
        }
        else if (layout->shockFrame < 12)
        {
            factor = (f32)(layout->shockFrame - 2) / 10.0f;
        }
        else if (layout->shockFrame < 18)
        {
            factor = 1.0f;
        }
        else if (layout->shockFrame < 20)
        {
            factor = 1.0f - (f32)(layout->shockFrame - 18) / 2.0f;
        }
        else
        {
            factor = 0.0f;
        }
        color.rgba[0] = 0xff;
        color.rgba[1] = 0xff;
        color.rgba[2] = 0xff;
        color.rgba[3] = (u8)(255.0f * factor);
        bpTexSetQuadColor(layout->quads[0].vertex, color.rgba);
        /* Quad 1 (frame 0xe), the same motion with later keys. */
        frame = bpTexGetFrame(table, 0xe);
        ox = 100.0f + posX;
        oy = 30.0f + posY;
        if (layout->shockFrame < 6)
        {
            cx = bppPanelOffset(ox, 5.0f);
            y = bppPanelOffset(oy, -4.0f);
        }
        else if (layout->shockFrame < 15)
        {
            u = 1.0f - (f32)(layout->shockFrame - 6) / 9.0f;
            cx = bppPanelOffset(ox, 5.0f * u);
            y = bppPanelOffset(oy, -4.0f * u);
        }
        else
        {
            cx = ox;
            y = oy;
        }
        cy = y + frame->height;
        corner[0].x = cx;
        corner[0].y = y;
        corner[1].x = cx + frame->width;
        corner[1].y = y;
        corner[2].x = cx + frame->width;
        corner[2].y = cy;
        corner[3].x = cx;
        corner[3].y = cy;
        for (k = 0; k < 4; k++)
        {
            corner[k].x -= cx;
            corner[k].y -= cy;
        }
        if (layout->shockFrame < 6)
        {
            angle = 0.0f;
        }
        else if (layout->shockFrame < 15)
        {
            u = 1.0f - (f32)(layout->shockFrame - 6) / 9.0f;
            angle = bppPanelTurns(0.02f * u * (f32)(layout->shockFrame & 1)) - bppPanelTurns(0.01f * u);
        }
        else
        {
            angle = 0.0f;
        }
        for (k = 0; k < 4; k++)
        {
            bppPanelRotatePoint(&corner[k].x, &corner[k].y, angle);
        }
        for (k = 0; k < 4; k++)
        {
            corner[k].x += cx;
            corner[k].y += cy;
        }
        bpTexSetQuadCorners(layout->quads[1].vertex, &corner[0].x);
        if (layout->shockFrame < 6)
        {
            factor = 0.0f;
        }
        else if (layout->shockFrame < 15)
        {
            factor = (f32)(layout->shockFrame - 6) / 9.0f;
        }
        else if (layout->shockFrame < 18)
        {
            factor = 1.0f;
        }
        else
        {
            factor = 1.0f - (f32)(layout->shockFrame - 18) / 2.0f;
        }
        color.rgba[0] = 0xff;
        color.rgba[1] = 0xff;
        color.rgba[2] = 0xff;
        color.rgba[3] = (u8)(255.0f * factor);
        bpTexSetQuadColor(layout->quads[1].vertex, color.rgba);
        /* Quad 2 (frame 0xe, two thirds as wide and turned by -72 degrees). */
        frame = bpTexGetFrame(table, 0xe);
        ox = 80.0f + posX;
        oy = 30.0f + posY;
        if (layout->shockFrame < 7)
        {
            cx = bppPanelOffset(ox, -3.0f);
            y = bppPanelOffset(oy, -5.0f);
        }
        else if (layout->shockFrame < 16)
        {
            u = 1.0f - (f32)(layout->shockFrame - 7) / 9.0f;
            cx = bppPanelOffset(ox, -3.0f * u);
            y = bppPanelOffset(oy, -5.0f * u);
        }
        else
        {
            cx = ox;
            y = oy;
        }
        cy = y + frame->height;
        corner[0].x = cx;
        corner[0].y = y;
        corner[1].x = cx + (s32)(frame->width * 2) / 3;
        corner[1].y = y;
        corner[2].x = cx + (s32)(frame->width * 2) / 3;
        corner[2].y = cy;
        corner[3].x = cx;
        corner[3].y = cy;
        for (k = 0; k < 4; k++)
        {
            corner[k].x -= cx;
            corner[k].y -= cy;
        }
        if (layout->shockFrame < 7)
        {
            angle = 0.0f;
        }
        else if (layout->shockFrame < 16)
        {
            u = 1.0f - (f32)(layout->shockFrame - 7) / 9.0f;
            angle = bppPanelTurns(0.02f * u * (f32)(layout->shockFrame & 1)) - bppPanelTurns(0.01f * u);
        }
        else
        {
            angle = 0.0f;
        }
        angle = angle + -1.2566371f;
        for (k = 0; k < 4; k++)
        {
            bppPanelRotatePoint(&corner[k].x, &corner[k].y, angle);
        }
        for (k = 0; k < 4; k++)
        {
            corner[k].x += cx;
            corner[k].y += cy;
        }
        bpTexSetQuadCorners(layout->quads[2].vertex, &corner[0].x);
        if (layout->shockFrame < 7)
        {
            factor = 0.0f;
        }
        else if (layout->shockFrame < 16)
        {
            factor = (f32)(layout->shockFrame - 7) / 9.0f;
        }
        else if (layout->shockFrame < 18)
        {
            factor = 1.0f;
        }
        else
        {
            factor = 1.0f - (f32)(layout->shockFrame - 18) / 2.0f;
        }
        color.rgba[0] = 0xff;
        color.rgba[1] = 0xff;
        color.rgba[2] = 0xff;
        color.rgba[3] = (u8)(255.0f * factor);
        bpTexSetQuadColor(layout->quads[2].vertex, color.rgba);
        break;
    }
    case BPP_BADSTATUS_LAYOUT_POISON:
    {
        BppParamLayout7* layout = &work->parameter.layout7;

        layout->timer++;
        for (i = 0; i < 4; i++)
        {
            layout->offset[i]++;
            if (layout->offset[i] >= 40)
            {
                layout->kind[i] = RpRandom() & 1;
                layout->spin[i] = RpRandom();
                layout->flip[i] = RpRandom() & 1;
                switch (layout->kind[i])
                {
                case 0:
                    frame = bpTexGetFrame(table, 0xf);
                    break;
                case 1:
                    frame = bpTexGetFrame(table, 0x10);
                    break;
                }
                bpTexSetQuadFrame(layout->quads[i].vertex, frame);
                layout->offset[i] = layout->offset[i] % 40;
            }
        }
        color.rgba[0] = 0xff;
        color.rgba[1] = 0xff;
        color.rgba[2] = 0xff;
        color.rgba[3] = 0xff;
        for (i = 0; i < 4; i++)
        {
            t = (f32)layout->offset[i] / 40.0f;
            factor = bppPanelRamp(t, &gBppPanelKeysLayout7);
            color.rgba[3] = (u8)(255.0f * factor);
            bpTexSetQuadColor(layout->quads[i].vertex, color.rgba);
        }
        for (i = 0; i < 4; i++)
        {
            t = (f32)(layout->offset[i] + 1) / 40.0f;
            factor = bppPanelEase(-1.0f, 0.0f, t);
            pathX = bppPanelLerp(&gBppPanelSwirlPath[i].a.x, &gBppPanelSwirlPath[i].b.x, 0.95f * factor);
            pathY = bppPanelLerp(&gBppPanelSwirlPath[i].a.y, &gBppPanelSwirlPath[i].b.y, 0.95f * factor);
            cx = pathX + (66.0f + posX);
            cy = pathY + (11.0f + posY);
            scale = 0.5f + 0.25f * t;
            angle = 6.2831855f * (f32)layout->spin[i] / 256.0f;
            switch (layout->flip[i])
            {
            case 0:
                angle = angle + 1.5707964f * t;
                break;
            case 1:
                angle = angle - 1.5707964f * t;
                break;
            }
            switch (layout->kind[i])
            {
            case 0:
                frame = bpTexGetFrame(table, 0xf);
                break;
            case 1:
                frame = bpTexGetFrame(table, 0x10);
                break;
            }
            centre[0] = cx;
            centre[1] = cy;
            size[0] = frame->width * scale;
            size[1] = frame->height * scale;
            aimX = bppPanelDelta(&gBppPanelSwirlPath[i].b.x, &gBppPanelSwirlPath[i].a.x);
            aimY = bppPanelDelta(&gBppPanelSwirlPath[i].b.y, &gBppPanelSwirlPath[i].a.y);
            direction[0] = aimX * cosf(angle) - aimY * sinf(angle);
            direction[1] = aimX * sinf(angle) + aimY * cosf(angle);
            bpTexSetQuadRotated(layout->quads[i].vertex, centre, direction, size);
        }
        break;
    }
    case BPP_BADSTATUS_LAYOUT_DEAD:
    {
        BppParamLayout8* layout = &work->parameter.layout8;

        frame = bpTexGetFrame(table, 0x11);
        corner[0].x = 39.0f + posX;
        corner[0].y = 13.0f + posY;
        corner[1].x = frame->width;
        corner[1].y = frame->height;
        bpTexSetQuadRect(layout->quads[0].vertex, &corner[0].x);
        break;
    }
    case 9:
    {
        BppParamLayout9* layout = &work->parameter.layout9;

        frame = bpTexGetFrame(table, 0);
        corner[0].x = 30.0f + (30.0f + posX);
        corner[0].y = 11.0f + (30.0f + posY);
        corner[1].x = frame->width;
        corner[1].y = frame->height;
        bpTexSetQuadRect(layout->quads[0].vertex, &corner[0].x);
        break;
    }
    default:
        break;
    }
}
#pragma pop

/* Render the party panel's parameter overlay for work->layout 0..10: set the overlay atlas (4) and per-layout render
 * states, then draw the quads of that layout (three spark quads for layout 0).
 * Counterpart of bppPanelAnimateParameterLayout (the animation) and bppPanelBuildParameterLayout (the build). */
// FUN_00232EA0
void bppPanelDrawParameterLayout(BppPanelWork* work)
{
    BppGaugeQuad* quads;
    void* table;
    s32 i;

    table = bpResGetTexture(4);
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, 2);
    switch (work->badStatusLayout)
    {
    case BPP_BADSTATUS_LAYOUT_CHARM:
        quads = work->parameter.layout0.quads;
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(bpTexGetFrame(table, 0)));
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x71801);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x48);
        for (i = 0; i < 3; i++)
        {
            BppGaugeQuad* quad = &quads[i];
            RwIm2DRenderTriangle(quad->vertex, 4, 0, 1, 2);
            RwIm2DRenderTriangle(quad->vertex, 4, 0, 2, 3);
        }
        break;
    case BPP_BADSTATUS_LAYOUT_DISTRESS:
        quads = work->parameter.layout1.quads;
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(bpTexGetFrame(table, 1)));
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x71801);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x48);
        for (i = 0; i < 3; i++)
        {
            BppGaugeQuad* quad = &quads[i * 2];
            RwIm2DRenderTriangle(quad->vertex, 4, 0, 1, 2);
            RwIm2DRenderTriangle(quad->vertex, 4, 0, 2, 3);
        }
        break;
    case BPP_BADSTATUS_LAYOUT_DIZZY:
        quads = work->parameter.layout2.quads;
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(bpTexGetFrame(table, 3)));
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x71801);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x48);
        for (i = 0; i < 3; i++)
        {
            BppGaugeQuad* quad = &quads[i];
            RwIm2DRenderTriangle(quad->vertex, 4, 0, 1, 2);
            RwIm2DRenderTriangle(quad->vertex, 4, 0, 2, 3);
        }
        break;
    case BPP_BADSTATUS_LAYOUT_FEAR:
        quads = work->parameter.layout3.quads;
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(bpTexGetFrame(table, 8)));
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x71801);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x48);
        RwIm2DRenderTriangle(quads->vertex, 4, 0, 1, 2);
        RwIm2DRenderTriangle(quads->vertex, 4, 0, 2, 3);
        RwIm2DRenderTriangle(quads[1].vertex, 4, 0, 1, 2);
        RwIm2DRenderTriangle(quads[1].vertex, 4, 0, 2, 3);
        break;
    case BPP_BADSTATUS_LAYOUT_RAGE:
    case BPP_BADSTATUS_LAYOUT_OVERHEAT:
        quads = work->parameter.layout4.quads;
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(bpTexGetFrame(table, 9)));
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x71801);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x48);
        for (i = 0; i < 2; i++)
        {
            BppGaugeQuad* quad = &quads[i];
            RwIm2DRenderTriangle(quad->vertex, 4, 0, 1, 2);
            RwIm2DRenderTriangle(quad->vertex, 4, 0, 2, 3);
        }
        break;
    case BPP_BADSTATUS_LAYOUT_FREEZE:
        quads = work->parameter.layout5.quads;
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(bpTexGetFrame(table, 11)));
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x71801);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x48);
        RwIm2DRenderTriangle(quads->vertex, 4, 0, 1, 2);
        RwIm2DRenderTriangle(quads->vertex, 4, 0, 2, 3);
        RwIm2DRenderTriangle(quads[1].vertex, 4, 0, 1, 2);
        RwIm2DRenderTriangle(quads[1].vertex, 4, 0, 2, 3);
        for (i = 0; i < 3; i++)
        {
            BppGaugeQuad* quad = quads + 2 + i;
            RwIm2DRenderTriangle(quad->vertex, 4, 0, 1, 2);
            RwIm2DRenderTriangle(quad->vertex, 4, 0, 2, 3);
        }
        break;
    case BPP_BADSTATUS_LAYOUT_SHOCK:
        quads = work->parameter.layout6.quads;
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(bpTexGetFrame(table, 13)));
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x71801);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x48);
        for (i = 0; i < 3; i++)
        {
            BppGaugeQuad* quad = &quads[i];
            RwIm2DRenderTriangle(quad->vertex, 4, 0, 1, 2);
            RwIm2DRenderTriangle(quad->vertex, 4, 0, 2, 3);
        }
        break;
    case BPP_BADSTATUS_LAYOUT_POISON:
        quads = work->parameter.layout7.quads;
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(bpTexGetFrame(table, 15)));
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x71801);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x48);
        for (i = 0; i < 4; i++)
        {
            BppGaugeQuad* quad = &quads[i];
            RwIm2DRenderTriangle(quad->vertex, 4, 0, 1, 2);
            RwIm2DRenderTriangle(quad->vertex, 4, 0, 2, 3);
        }
        break;
    case BPP_BADSTATUS_LAYOUT_DEAD:
        quads = work->parameter.layout8.quads;
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(bpTexGetFrame(table, 17)));
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
        RwIm2DRenderTriangle(quads->vertex, 4, 0, 1, 2);
        RwIm2DRenderTriangle(quads->vertex, 4, 0, 2, 3);
        break;
    case 9:
        quads = work->parameter.layout9.quads;
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(bpTexGetFrame(table, 0)));
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x71801);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x48);
        RwIm2DRenderTriangle(quads->vertex, 4, 0, 1, 2);
        RwIm2DRenderTriangle(quads->vertex, 4, 0, 2, 3);
        break;
    default:
        break;
    }
}

// FUN_00233790
void bppPanelRequestStatusRefresh(BppPanelWork* work)
{
    work->flags |= BPP_PANEL_FLAG_STATUS_REFRESH;
}

// FUN_002337B0
void bppPanelCancelStatusRefresh(BppPanelWork* work)
{
    work->refreshTimer = 0;
    work->flags |= BPP_PANEL_FLAG_STATUS_REFRESH_PENDING;
    work->flags &= ~BPP_PANEL_FLAG_STATUS_REFRESH;
}

// FUN_002337E0
void bppPanelActivateDetail(BppPanelWork* work)
{
    K_ASSERT((~work->flags & BPP_PANEL_FLAG_VISIBLE) != 0, 0xb4e);
    work->detailTimer = 0;
    work->flags |= BPP_PANEL_FLAG_DETAIL_ACTIVE;
    work->flags |= BPP_PANEL_FLAG_VISIBLE;
}

// FUN_00233850
void bppPanelDeactivateDetail(BppPanelWork* work)
{
    K_ASSERT(work->flags & BPP_PANEL_FLAG_VISIBLE, 0xb58);
    work->flags &= ~BPP_PANEL_FLAG_DETAIL_ACTIVE;
    work->detailTimer = 0;
    work->flags |= BPP_PANEL_FLAG_DETAIL_CLOSING;
    work->flags &= ~BPP_PANEL_FLAG_VISIBLE;
}

// FUN_002338D0
void bppPanelShow(BppPanelWork* work)
{
    work->flags |= BPP_PANEL_FLAG_VISIBLE;
}

/* Starts the damage flash of a party member's panel: the timer restarts and the flag makes bppPanelUpdateLayout / bppPanelRenderQuads draw a
 * dark red tint (50, 0, 0) while the timer is below 11 that fades back to white by 16, with the quads shaken by gBppPanelPopOffsetHead / Tail.
 * The only caller chain is bppMainStartDamageFlash <- bpRootStartPanelDamageFlash <- btlTargetUpdateResultPacket (a PC loses hp or sp). */
// FUN_002338F0
void bppPanelStartDamageFlash(BppPanelWork* work)
{
    work->damageFlashTimer = 0;
    work->flags |= BPP_PANEL_FLAG_DAMAGE_FLASH;
}

// FUN_00233910
void bppPanelEnableActionOverlay(BppPanelWork* work)
{
    work->flags |= BPP_PANEL_FLAG_ACTION_OVERLAY;
}

// FUN_00233930
void bppPanelDisableActionOverlay(BppPanelWork* work)
{
    work->flags &= ~BPP_PANEL_FLAG_ACTION_OVERLAY;
}

// FUN_00233950
void bppPanelSetPrimaryAnimation(float value, BppPanelWork* work)
{
    work->primaryAnimation = value;
}

// FUN_00233960
void bppPanelSetSecondaryAnimation(float value, BppPanelWork* work)
{
    work->secondaryAnimation = value;
}
