#include "Main/Social/sfl_res.h"
#include "include_asm.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Kosaka/k_assert.h"
#include "rw/rwplcore.h"
#include "rw/rwcore.h"

#include "h_cdvd.h"
#include "Graphics/Model/mdlEffect.h"
#include "Kernel/Kwln/kwln.h"
#include "h_fade.h"
#include "Main/Social/sfl_ground.h"
#include "Main/Battle/Result/brp_birth.h"
#include "Main/Battle/Result/brp_res.h"
#include "rw/rtquat.h"
#include "Main/Social/sfl_result.h"
#include "Main/g_data.h"
#include "Main/Battle/Data/datPersona.h"
#include "libm.h"
#include "nmCmdList.h"
#include "h_snd.h"
#include "Main/Social/gc_res.h"
#include "Main/Social/gc_model.h"
#include "Main/Battle/Panel/sfl_data.h"
#include "hsndIds.h"
#include "Main/Battle/Result/br_cardIds.h"
#define BRP_RES_ALLOC(size, flags) \
    RwMalloc((size), (flags))
#include "Utils.h"
#include "libc.h"
/* Declarations the P4 twin bodies below need (tools/twin_cleanup.py). */
typedef void (*BpEffectSetRenderState)(s32 state, u32 value);
typedef void (*BpEffectRenderQuad)(void* quad, s32 layer, s32 group, s32 pass, s32 blend);







static const BrpBirthVec sBrpBirthTranslation = {0.0f, 100.0f, 200.0f};
static const BrpBirthVec sBrpBirthCameraAxis = {0.0f, 1.0f, 0.0f}; // 0068e908
static const BrpBirthVec sBrpBirthTiltAxis = {0.0f, 1.0f, 0.0f};   // 0068e918
extern void sflGroundDraw(void);
extern void sflDataSetupFramePanel(void* frame);
extern void sflDataSetupLayoutPanel(void* frame);
extern void pscModelSetPersonaSpriteId(void* frame, u16 value);
extern void pscModelDraw(void* frame);
extern void gcResRequestPersonaCardTexture(s32 value);
extern void mdlEffectDestroy(void* resource);
extern void mdlEffectFlushInLayer(void* effect, s32 layer);
extern KwlnTask* psModelCreateTask(KwlnTask* parent, s32 kind);
extern u32 psModelSetPersona(KwlnTask* task, u16 personaId);
extern void brpResRequestBirthArchive(void);
extern void brpResShutdown(void);

#define BRP_BIRTH_ALLOC(size, flags) \
    RwMalloc((size), (flags))


/* Start the persona birth scene when its archive is loaded: camera near 100 / far 1000, rotated 180 degrees about the
 * camera axis, mode 0 builds the layout panel with the date and mode 1 the frame panel of a suit card, panel at (0,
 * 100, 0) scaled 10, fade in, ground, the effect object from the birth archive in white, flags |= 1, state 1. */
// Provisional name: ran once in the forced birth run (flip 11236, 11 flips after the archive finished at 11225, with brpBirthIsTransitioning = 1 from 11237), matching brp_seq.c:514-518 (birthStep 3 waits for IsLoading == 0 and the fade, then starts the scene); mode 0 (persona card) only, the gift mode 1 and the first on-screen moment are unwitnessed
// FUN_0024A870
void brpBirthStartScene(void)
{
    BrpBirthWork* work;
    RwCamera* camera;
    RwFrame* cameraFrame;
    BrpBirthFrame* frame;
    void* resource;
    RwRGBA color;
    BrpBirthVec translation;
    BrpBirthVec axis;

    K_ASSERT(gBrpBirthWork != NULL, 0x7f);
    work = gBrpBirthWork;
    translation = sBrpBirthTranslation;
    axis = sBrpBirthCameraAxis;
    camera = kwlnGetMainCamera();
    RwCameraSetNearClipPlane(camera, 100.0f);
    RwCameraSetFarClipPlane(camera, 1000.0f);
    cameraFrame = camera->object.object.parent;
    RwFrameRotate(cameraFrame, &axis, 180.0f, rwCOMBINEREPLACE);
    RwFrameTranslate(cameraFrame, &translation, 2);

    switch (work->mode)
    {
    case 0:
        sflDataSetupLayoutPanel(&work->frame);
        frame = &work->frame;
        pscModelSetPersonaSpriteId(frame, work->date);
        break;
    case 1:
        sflDataSetupFramePanel(&work->frame);
        frame = &work->frame;
        pscModelSetSuitSpriteId(frame, 0, 0xE);
        break;
    }
    pscModelSetSpriteMesh(frame, &work->tileMesh);

    work->tileMesh.lightPosition.x = 500.0f;
    work->tileMesh.lightPosition.y = 100.0f;
    work->tileMesh.lightPosition.z = 500.0f;
    frame->position.x = 0.0f;
    frame->position.y = 100.0f;
    frame->position.z = 0.0f;
    frame->rotation.real = 1.0f;
    frame->rotation.imag.x = 0.0f;
    frame->rotation.imag.y = 0.0f;
    frame->rotation.imag.z = 0.0f;
    frame->axisScale.x = 10.0f;
    frame->axisScale.y = 10.0f;
    frame->axisScale.z = 10.0f;

    H_Fade_FadeIn();
    sflGroundStartBackdrop();
    work->orbitClock = 0;
    resource = brpResGetArchiveData(0);
    work->objects[2] = mdlEffectCreateFromResource(resource);
    work->flags |= BRP_BIRTH_FLAG_HAS_EFFECT_SLOT_2;
    color.r = 0xFF;
    color.g = 0xFF;
    color.b = 0xFF;
    color.a = 0xFF;
    mdlEffectSetPackedColor(work->objects[2], &color);
    work->flags |= BRP_BIRTH_FLAG_TRANSITIONING;
    work->state = 1;
}

// Provisional name: The fade handoff to the outer sequence is unverified (the body calls FadeOut, SetType, FadeIn in a row)
// FUN_0024aa90
void brpBirthBeginExit(void)
{
    BrpBirthWork* work;

    K_ASSERT(gBrpBirthWork != NULL, 0x7f);
    work = gBrpBirthWork;
    H_Fade_FadeOut();
    H_Fade_SetType(HFADE_ANMAREA);
    H_Fade_FadeIn();
    work->flags |= BRP_BIRTH_FLAG_TRANSITIONING;
    work->state = 8;
}

// Provisional name: ran once in the forced run (flip 11220, logged args (14, 14): the function takes one argument, the second value is the leftover register, right after brpBirthCreate and brpResInit); brp_seq.c:477 passes work->evolvePersonaId, so the 'date' word is a persona id (a shift / evolution target, here 14); 'birth' versus 'shift / evolution' is not settled
// FUN_0024AB10
void brpBirthStartPersona(s32 date)
{
    BrpBirthWork* work;

    K_ASSERT(gBrpBirthWork != NULL, 0x7f);
    work = gBrpBirthWork;
    work->date = (u16)date;
    work->message = psModelCreateTask(NULL, 1);
    work->flags |= BRP_BIRTH_FLAG_HAS_MODEL_TASK;
    psModelSetPersona(work->message, work->date);
    brpResRequestBirthArchive();
    gcResRequestPersonaCardTexture(date);
    work->mode = 0;
    work->flags |= BRP_BIRTH_FLAG_LOADING;
}

// Provisional name: never ran; named after its callee gcResRequestSuitCardTexture(0, 0xe) and mode = 1 (the gift branch of brpSeqUpdate calls it)
// FUN_0024abd0
void brpBirthStartSuitCard(void)
{
    BrpBirthWork* work;

    K_ASSERT(gBrpBirthWork != NULL, 0x7f);
    work = gBrpBirthWork;
    brpResRequestBirthArchive();
    gcResRequestSuitCardTexture(0, 0xe);
    work->mode = 1;
    work->flags |= BRP_BIRTH_FLAG_LOADING;
}

// Provisional name: ran in the forced run: returns 2 at flips 11221-11225 (flags & 2 set by the starters) and 0 from 11226, one flip after brpResIsBirthArchiveLoading() returned 0 at 11225, so the loading meaning is witnessed; the unit's 'birth' reading is the same open point as brpBirthCreate
// FUN_0024ac40
u32 brpBirthIsLoading(void)
{
    K_ASSERT(gBrpBirthWork != NULL, 0x7f);
    return gBrpBirthWork->flags & BRP_BIRTH_FLAG_LOADING;
}

/* Shut down the persona birth scene.
 * Asserts the loading flag is clear, shuts down the ground and sfl resources (sflGround, sflResShutdown), the brp
 * resources, the objects (mdlEffectDestroy when flags & 0x10) and the message task. */
// Provisional name: never ran; shuts down ground, sfl and brp resources, objects and the message task
// FUN_0024AC90
void brpBirthDestroy(void)
{
    BrpBirthWork* work;

    K_ASSERT(gBrpBirthWork != NULL, 0x7f);
    work = gBrpBirthWork;
    K_ASSERT((~work->flags & 2) != 0, 0x103);
    sflGroundShutdown();
    sflResShutdown();
    brpResShutdown();
    gcResShutdown();
    if ((work->flags & BRP_BIRTH_FLAG_HAS_EFFECT_SLOT_0) != 0)
    {
        mdlEffectDestroy(work->objects[0]);
    }
    if ((work->flags & 0x20) != 0)
    {
        mdlEffectDestroy(work->objects[1]);
    }
    if ((work->flags & BRP_BIRTH_FLAG_HAS_EFFECT_SLOT_2) != 0)
    {
        mdlEffectDestroy(work->objects[2]);
    }
    if ((work->flags & BRP_BIRTH_FLAG_HAS_EFFECT_SLOT_3) != 0)
    {
        mdlEffectDestroy(work->objects[3]);
    }
    if ((work->flags & BRP_BIRTH_FLAG_MODEL_START_ATTEMPTED) != 0)
    {
        kwlnTaskDestroyWithHierarchy(work->message);
    }
    if ((work->flags & BRP_BIRTH_FLAG_CARD_REQUESTS_DRAINED) != 0)
    {
        sflDataNoOp(&work->frame);
    }
    RwFree(work);
    gBrpBirthWork = NULL;
}

extern void brpResUpdate(void);
extern u32 psModelIsReady(KwlnTask* task);
extern u32 psModelStartAnim(KwlnTask* task, u32 animId, u32 blendFrames, u32 flags);
extern void psModelAddFlags(KwlnTask* task, s32 flags);
extern void brpResRequestCombineMessages(void);

// Provisional name: ran in the forced run every flip from 11220 (300 logged calls): returns 1 for the first six calls (11220-11224, archive loading) then 0; what the caller does with the value was not read; unit word as brpBirthCreate
// FUN_0024ADF0
void brpBirthUpdate(void)
{
    BrpBirthWork* work;
    BrpBirthFrame* frame;
    f32 opacity;
    f32 angle;
    f32 orbitAngle;
    RwV3d axis;
    RwV3d origin;
    RwRGBA color;
    u32 flags;

    K_ASSERT(gBrpBirthWork != NULL, 0x7f);
    work = gBrpBirthWork;
    axis = sBrpBirthTiltAxis;
    brpResUpdate();
    sflResUpdate();
    gcResUpdate();
    flags = work->flags;
    if (flags & BRP_BIRTH_FLAG_LOADING) {
        switch (work->mode) {
        case 0:
            if (~flags & 4) {
                if (psModelIsReady(work->message) != 0)
                    break;
                psModelStartAnim(work->message, 0, 0, 1);
                work->flags |= BRP_BIRTH_FLAG_MODEL_START_ATTEMPTED;
            }
            if ((~work->flags & 8) && gcResHasPendingRequests() == 0)
                work->flags |= BRP_BIRTH_FLAG_CARD_REQUESTS_DRAINED;
            flags = work->flags;
            if ((flags & BRP_BIRTH_FLAG_MODEL_START_ATTEMPTED) && (flags & BRP_BIRTH_FLAG_CARD_REQUESTS_DRAINED) && brpResIsBirthArchiveLoading() == 0)
                work->flags &= ~2u;
            break;
        case 1:
            if ((~flags & 8) && gcResHasPendingRequests() == 0)
                work->flags |= BRP_BIRTH_FLAG_CARD_REQUESTS_DRAINED;
            if ((work->flags & BRP_BIRTH_FLAG_CARD_REQUESTS_DRAINED) && brpResIsBirthArchiveLoading() == 0)
                work->flags &= ~2u;
            break;
        }
    }
    if (work->state != 0) {
        sflGroundUpdate();
        switch (work->state) {
        case 1:
            if (H_Fade_IsFadeOutDone() != 0) {
                work->timer = 0;
                work->state = 2;
            }
            break;
        case BRP_BIRTH_STATE_HOLD_CARD_TRANSPARENT:
            if (work->timer < 30) {
                work->timer++;
            } else {
                work->timer = 0;
                work->state = 3;
            }
            break;
        case BRP_BIRTH_STATE_FADE_CARD_IN:
            if (work->timer < 40) {
                work->timer++;
            } else {
                sdkSndStartStream(HSND_BANK_BATTLE_SE, 0, HSND_BSE_GROUP_RESULTS, HSND_BSE_BIRTH_PANEL_TURN_START);
                work->timer = 0;
                work->state = 4;
            }
            break;
        case BRP_BIRTH_STATE_TURN_CARD:
            if (work->timer < 20) {
                work->timer++;
                color.r = 255;
                color.g = 0;
                color.b = 0;
                color.a = 255.0f - (255.0f * (f32)work->timer / 20.0f);
                mdlEffectSetPackedColor(work->objects[2], &color);
            } else {
                switch (work->mode) {
                case 0:
                    work->timer = 0;
                    work->state = 5;
                    break;
                case 1:
                    work->objects[1] = mdlEffectCreateFromResource(brpResGetArchiveData(1));
                    work->flags |= 0x20;
                    origin.x = 0.0f;
                    origin.y = 100.0f;
                    origin.z = 0.0f;
                    mdlEffectSetChildPositionVec(work->objects[1], &origin.x);
                    sdkSndStartStream(HSND_BANK_BATTLE_SE, 0, HSND_BSE_GROUP_RESULTS, HSND_BSE_BIRTH_EFFECT_START);
                    work->flags &= ~1u;
                    work->state = 7;
                    break;
                }
                color.r = 0;
                color.g = 0;
                color.b = 0;
                color.a = 0;
                mdlEffectSetPackedColor(work->objects[2], &color);
            }
            break;
        case BRP_BIRTH_STATE_WAIT_PERSONA_EFFECT:
            if (work->timer < 30) {
                work->timer++;
            } else {
                K_ASSERT(~work->flags & 0x10, 0x1bf);
                work->objects[0] = mdlEffectCreateFromResource(brpResGetArchiveData(2));
                work->flags |= BRP_BIRTH_FLAG_HAS_EFFECT_SLOT_0;
                origin.x = 0.0f;
                origin.y = 100.0f;
                origin.z = -500.0f;
                mdlEffectSetChildPositionVec(work->objects[0], &origin.x);
                sdkSndStartStream(HSND_BANK_BATTLE_SE, 0, HSND_BSE_GROUP_RESULTS, HSND_BSE_BIRTH_EFFECT_START);
                work->timer = 0;
                work->state = 6;
            }
            break;
        case BRP_BIRTH_STATE_FADE_CARD_OUT:
            if (work->timer == 30) {
                psModelAddFlags(work->message, 1);
                K_ASSERT(~work->flags & 0x100, 0x1d6);
                work->objects[3] = mdlEffectCreateFromResource(brpResGetArchiveData(3));
                work->flags |= BRP_BIRTH_FLAG_HAS_EFFECT_SLOT_3;
                origin.x = 0.0f;
                origin.y = -60.0f;
                origin.z = -50.0f;
                mdlEffectSetChildPositionVec(work->objects[3], &origin.x);
            }
            if (work->timer < 60) {
                work->timer++;
            } else {
                work->timer = 0;
                brpResRequestCombineMessages();
                work->state = 10;
            }
            break;
        case BRP_BIRTH_STATE_WAIT_COMBINE_MESSAGES:
            if (brpResIsCombineMessagesLoading() == 0) {
                nmMesWindowOpenCurrent(brpResGetCombineMessages());
                nmMesWindowSetCurrentString(1, datPersonaGetRow(work->date));
                nmMesWindowRequestCurrentMessage(datGetPersonaArrivalMessage(work->date));
                work->state = 11;
            }
            break;
        case 11:
            nmMesWindowUpdateCurrent(1);
            if (nmMesWindowCurrentOpenState() == 0) {
                nmMesWindowCloseCurrent(1);
                fclDestroyMessage();
                work->state = 7;
                work->flags &= ~1u;
            }
            break;
        case 8:
            if (H_Fade_IsFadeOutDone() != 0) {
                if (work->flags & BRP_BIRTH_FLAG_HAS_EFFECT_SLOT_0) {
                    mdlEffectDestroy(work->objects[0]);
                    work->flags &= ~0x10u;
                }
                if (work->flags & BRP_BIRTH_FLAG_HAS_EFFECT_SLOT_3) {
                    mdlEffectDestroy(work->objects[3]);
                    work->flags &= ~0x100u;
                }
                if (work->flags & 0x20) {
                    mdlEffectDestroy(work->objects[1]);
                    work->flags &= ~0x20u;
                }
                if (work->flags & BRP_BIRTH_FLAG_HAS_EFFECT_SLOT_2) {
                    mdlEffectDestroy(work->objects[2]);
                    work->flags &= ~0x40u;
                }
                work->flags &= ~1u;
                work->state = 0;
            }
            break;
        }
        frame = &work->frame;
        /* Only the animation states refresh the opacity and tilt. */
        switch (work->state) {
        case 1:
        case BRP_BIRTH_STATE_HOLD_CARD_TRANSPARENT:
            opacity = 0.0f;
            break;
        case BRP_BIRTH_STATE_FADE_CARD_IN:
            opacity = (f32)work->timer / 40.0f;
            break;
        case BRP_BIRTH_STATE_TURN_CARD:
        case BRP_BIRTH_STATE_WAIT_PERSONA_EFFECT:
            opacity = 1.0f;
            break;
        case BRP_BIRTH_STATE_FADE_CARD_OUT:
            opacity = 1.0f - (f32)work->timer / 60.0f;
            break;
        case 7:
            switch (work->mode) {
            case 0:
                opacity = 0.0f;
                break;
            case 1:
                opacity = 1.0f;
                break;
            }
            break;
        case 8:
            switch (work->mode) {
            case 0:
                opacity = 0.0f;
                break;
            case 1:
                opacity = 1.0f;
                break;
            }
            break;
        }
        work->orbitClock++;
        orbitAngle = 3.1415927f * (2.0f * -((f32)work->orbitClock / 50.0f));
        work->tileMesh.lightPosition.x = -300.0f * sinf(orbitAngle);
        work->tileMesh.lightPosition.z = -300.0f * cosf(orbitAngle);
        work->tileMesh.lightPosition.y = 400.0f * cosf(3.1415927f * (2.0f * ((f32)work->orbitClock / 30.0f))) + 100.0f;
        color.r = 255;
        color.g = 255;
        color.b = 255;
        color.a = 255.0f * opacity;
        pscPanelSetColor(frame, &color);
        switch (work->state) {
        case 1:
        case BRP_BIRTH_STATE_HOLD_CARD_TRANSPARENT:
        case BRP_BIRTH_STATE_FADE_CARD_IN:
            angle = 180.0f;
            break;
        case BRP_BIRTH_STATE_TURN_CARD: {
            f32 fraction = (f32)work->timer / 20.0f;
            angle = 180.0f;
            fraction = 1.0f - fraction;
            angle *= fraction;
            break;
        }
        case BRP_BIRTH_STATE_WAIT_PERSONA_EFFECT:
        case BRP_BIRTH_STATE_FADE_CARD_OUT:
        case 7:
        case 8:
            angle = 0.0f;
            break;
        }
        RtQuatRotate(&frame->rotation, &axis, angle, rwCOMBINEREPLACE);
        if (work->flags & BRP_BIRTH_FLAG_HAS_MODEL_TASK)
            psModelSetPersona(work->message, work->date);
    }
}



/* Draw the persona birth scene.
 * When state != 0 draws the sfl ground (sflGroundDraw) and, with flag 8, the frame models (sflDataUpdatePanelModel
 * sflDataUpdatePanelModel, pscModelDraw). */
// Provisional name: never ran; draws the sfl ground and, with flag 8, the frame models: pure description
// FUN_0024B8A0
void brpBirthDraw(void)
{
    BrpBirthWork* work;

    K_ASSERT(gBrpBirthWork != NULL, 0x7f);
    work = gBrpBirthWork;
    if (work->state != 0)
    {
        sflGroundDraw();
        if ((work->flags & BRP_BIRTH_FLAG_CARD_REQUESTS_DRAINED) != 0)
        {
            sflDataUpdatePanelModel(&work->frame);
            pscModelDraw(&work->frame);
        }
        if ((work->flags & BRP_BIRTH_FLAG_HAS_EFFECT_SLOT_0) != 0)
        {
            mdlEffectCommitAndAdvance(work->objects[0]);
            mdlEffectFlushInLayer(work->objects[0], 5);
        }
        if ((work->flags & BRP_BIRTH_FLAG_HAS_EFFECT_SLOT_3) != 0)
        {
            mdlEffectSetUniformScale(work->objects[3], 0.4f);
            mdlEffectCommitAndAdvance(work->objects[3]);
            mdlEffectFlushInLayer(work->objects[3], 5);
        }
        if ((work->flags & 0x20) != 0)
        {
            mdlEffectCommitAndAdvance(work->objects[1]);
            mdlEffectFlushInLayer(work->objects[1], 5);
        }
        if ((work->flags & BRP_BIRTH_FLAG_HAS_EFFECT_SLOT_2) != 0)
        {
            mdlEffectCommitAndAdvance(work->objects[2]);
            mdlEffectFlushInLayer(work->objects[2], 5);
        }
    }
}

// Provisional name: ran in the forced run: returns 1 in all 300 polls from flip 11237 on (the forced scene stays in its transition for 20,000 flips, so the clearing at state 7 / the message wait was never seen); bit 0 of flags also covers the evolution message wait
// FUN_0024b9e0
u32 brpBirthIsTransitioning(void)
{
    K_ASSERT(gBrpBirthWork != NULL, 0x7f);
    return gBrpBirthWork->flags & BRP_BIRTH_FLAG_TRANSITIONING;
}





















/* gBaiEffectWork: panel effect work installed by baiMainInit. */


