#include "Kosaka/k_assert.h"
#include "Main/datSocialLink.h"
#include "temporary.h"
#include "temporary.h"
#include "Event/mt_evtMessage.h"
#include "Event/mt_evtDraw.h"
#include "h_sfd_async.h"
#include "rw/rwcore.h"
#include "rw/std/math.h"
#include "Graphics/Model/mdlManager.h"
#include "Graphics/Model/mdlEffect.h"
#include "Scene/resrcManager.h"
#include "Scene/mt_scene.h"
#include "Kernel/Kwln/kwln.h"
#include "Kernel/Kwln/kwlnTask.h"

#include "Kernel/Kwln/kwlnTask.h"
#include "Main/Battle/Data/datCalc.h"
#include "Scene/mt_sceneFunc.h"
#include "Event/mt_evtMisc.h"
#include "itfMesRecords.h"
#include "itfMesIds.h"

// Message work helpers defined in this unit.
void FUN_0039f2a0(void);
void FUN_0039f350(void);
void FUN_003a3060(s32 stream);

extern u8 *comuGetEventPlaceName(u32 placeId);
extern u8 *comuDataGetUltimatePersonaName(int socialLink);
void itfMesMngSetRowState(s32 windowIndex, s32 state);
void itfMesMngCloseWindow(s32 windowIndex);
void itfMesMngReleaseRowText(s32 windowIndex, s32 releaseLabel);
void itfMesMngClearFlagBits(s32 windowIndex, u32 mask);
extern u8 *comuGetLinkTitle(int socialLink);
extern u8 *h_campGetSocialLinkTitle(s32 socialLink, s32 rank);
extern s8 FUN_0016dba0(s16 socialLink);
extern u32 itfMesMngGetRecordCount(int windowIndex);
extern void itfMesMngSetVariable(); // unprototyped in retail callers (arguments keep their own widths)
extern s8 datGetSocialLinkLevel(s16 socialLink);
extern u32 itfMesMngGetRecordKind(int windowIndex, int recordIndex);

#ifndef CONCAT44
#define CONCAT44(hi,lo) ((((u64)(hi)) << 32) | (u32)(lo))
#endif

/* Region 0x390000-0x3CFFFF recovered prototypes */
void evtMessageWindowClose(EvtMessageWindow* window);
void evtMessageWindowSetNumberArg(EvtMessageWindow* window, s32 slot, s32 value);
void evtMessageWindowResetTyped(EvtMessageWindow* window);
void evtMessageWindowSetHiddenMask(EvtMessageWindow* window, u32 hiddenMask);
s32 evtMessageWindowGetResult(EvtMessageWindow* window);
extern u16 MT_Scene_CreateResType06(u32 resId, const void* effectSrc, u8 mode);

/* Region call-cast macros */

// FUN_0039EC70
s32 evtMessageWindowOpenType0(EvtMessageWindow* window, BmdHeader* bmd)
{
    s32 handle;
    u32 wasOpen;

    wasOpen = window->opened != 0;
    if (wasOpen == 1) {
        K_Assert("mt_evtMessage.c", 0x1f);
    }
    window->type = 0;
    handle = itfMesMngInitialize(bmd);
    itfMesMngChangeWindowType(handle, ITF_MES_WINDOW_DIALOG, 0);
    window->handle = handle;
    if (handle < 0) {
        K_Assert("mt_evtMessage.c", 0x27);
    }
    window->opened = 1;
    return handle;
}
// FUN_0039ED20
s32 evtMessageWindowOpenType1(EvtMessageWindow* window, BmdHeader* bmd)
{
    s32 handle;
    u32 wasOpen;

    wasOpen = window->opened != 0;
    if (wasOpen == 1) {
        K_Assert("mt_evtMessage.c", 0x1f);
    }
    window->type = 1;
    handle = itfMesMngInitialize(bmd);
    itfMesMngChangeWindowType(handle, ITF_MES_WINDOW_DIALOG, 0);
    window->handle = handle;
    if (handle < 0) {
        K_Assert("mt_evtMessage.c", 0x27);
    }
    window->opened = 1;
    return handle;
}
// FUN_0039EDD0
s32 evtMessageWindowOpenType2(EvtMessageWindow* window, BmdHeader* bmd)
{
    s32 handle;
    u32 wasOpen;

    wasOpen = window->opened != 0;
    if (wasOpen == 1) {
        K_Assert("mt_evtMessage.c", 0x1f);
    }
    window->type = 2;
    handle = itfMesMngInitialize(bmd);
    itfMesMngChangeWindowType(handle, ITF_MES_WINDOW_DIALOG, 0);
    window->handle = handle;
    if (handle < 0) {
        K_Assert("mt_evtMessage.c", 0x27);
    }
    window->opened = 1;
    return handle;
}


// FUN_0039EE80
void evtMessageWindowClose(EvtMessageWindow* window)
{
  if (evtMessageWindowOpenTest(window)) {
    FUN_0039f350();
    FUN_003a3060(window->handle);
    window->opened = 0;
    memset(window,0,sizeof(EvtMessageWindow));
  }
  return;
}

// FUN_0039EEE0
u32 evtMessageWindowIsOpen(EvtMessageWindow *window)
{
    return window->opened != 0;
}
// FUN_0039EEF0
void evtMessageWindowSetNumberArg(EvtMessageWindow* window, s32 slot, s32 value)
{
    if (evtMessageWindowOpenTest(window)) {
        itfMesMngSetVariable(window->handle, slot, value, ITF_MES_VAR_NUMBER);
    }
}
// FUN_0039EF30
void evtMessageWindowSetTextArg(EvtMessageWindow* window, s32 slot, const void* text)
{
    if (evtMessageWindowOpenTest(window)) {
        itfMesMngSetVariableText(window->handle, slot, text);
    }
}
// FUN_0039EF70
void evtMessageWindowSetLinkTitleArg(EvtMessageWindow* window, u32 slot, s32 socialLink)
{
    u8* data;

    data = comuGetLinkTitle(socialLink);
    if (evtMessageWindowOpenTest(window)) {
        itfMesMngSetVariableText(window->handle, slot, data);
    }
}
// FUN_0039EFD0
void evtMessageWindowSetLinkArcanaNameArg(EvtMessageWindow* window, s32 slot, s32 socialLink)
{
    s8 index;
    const char* value;

    index = datGetSocialLinkArcana(socialLink);
    value = datCalcGetArcanaName(index);
    if (evtMessageWindowOpenTest(window)) {
        itfMesMngSetVariableText(window->handle, slot, value);
    }
}
// FUN_0039F050
void evtMessageWindowSetLinkLevelArg(EvtMessageWindow* window, u32 slot, s32 socialLink)
{
    s32 level;

    level = datGetSocialLinkLevel(socialLink);
    if (evtMessageWindowOpenTest(window)) {
        itfMesMngSetVariable(window->handle, slot, level, ITF_MES_VAR_NUMBER);
    }
}
// FUN_0039F0C0
void evtMessageWindowSetEventPlaceArg(EvtMessageWindow* window, u32 slot, u8 placeId)
{
    u8* data;

    data = comuGetEventPlaceName(placeId);
    if (evtMessageWindowOpenTest(window)) {
        itfMesMngSetVariableText(window->handle, slot, data);
    }
}
// FUN_0039F120
void evtMessageWindowSetLinkRankTitleArg(EvtMessageWindow* window, s32 slot, s32 socialLink, s32 rank)
{
    u8* data;

    data = h_campGetSocialLinkTitle(socialLink, rank);
    if (evtMessageWindowOpenTest(window)) {
        itfMesMngSetVariableText(window->handle, slot, data);
    }
}
// FUN_0039F190
void evtMessageWindowSetUltimatePersonaNameArg(EvtMessageWindow* window, s32 slot, s32 socialLink)
{
    s8 index;
    u8* data;

    index = datGetSocialLinkArcana(socialLink);
    data = comuDataGetUltimatePersonaName(index);
    if (evtMessageWindowOpenTest(window)) {
        itfMesMngSetVariableText(window->handle, slot, data);
    }
}
// FUN_0039F210
void evtMessageWindowRequest(EvtMessageWindow* window,s32 messageIndex,s32 choiceIndex,s32 resultSlot)
{
  if (evtMessageWindowOpenTest(window)) {
    if (window->requestState != 0) {
      FUN_0039f2a0();
    }
    window->requestState = 1;
    window->pendingArgs[0] = messageIndex;
    window->pendingArgs[1] = choiceIndex;
    window->pendingArgs[2] = resultSlot;
    window->result = -1;
  }
  return;
}
// FUN_0039F2A0
void evtMessageWindowReset(EvtMessageWindow* window)
{
  s32 stream;

  stream = window->handle;
  if ((u8)(window->opened != 0)) {
    if (window->requestState != 0) {
      itfMesMngSetRowState(stream,0);
      itfMesMngCloseWindow(stream);
      itfMesMngReleaseRowText(stream,0);
      itfMesMngClearFlagBits(stream,ITF_MES_AUTO_END);
      itfMesMngClearFlagBits(stream,ITF_MES_NO_MARKER);
      itfMesMngSetRowState(stream,1);
      window->requestState = 0;
    }
  }
  return;
}


// FUN_0039F350
void evtMessageWindowResetTyped(EvtMessageWindow* window)
{
  s32 stream;
  u8 open;

  open = window->opened != 0;
  if (open && (window->requestState != 0)) {
    stream = window->handle;
    if (open && (window->requestState != 0)) {
      itfMesMngSetRowState(stream,0);
      itfMesMngCloseWindow(stream);
      itfMesMngReleaseRowText(stream,0);
      itfMesMngClearFlagBits(stream,ITF_MES_AUTO_END);
      itfMesMngClearFlagBits(stream,ITF_MES_NO_MARKER);
      itfMesMngSetRowState(stream,1);
      window->requestState = 0;
    }
  }
  return;
}

/* Per-frame update of the event message window: shows the requested message, runs its choice and publishes the
 * answer. */
// FUN_0039F410
void evtMessageWindowUpdate(EvtMessageWindow* window)
{
    s32 windowType;
    s32 handle;
    s32 status;
    u32 selection;
    s32 argument;
    s32 quarter;

    if (evtMessageWindowOpenTest(window) != 0) {
        handle = window->handle;
        switch (window->requestState) {
        case 0:
            break;
        case 1:
            argument = window->pendingArgs[0];
            if (argument >= 0) {
                windowType = window->type;
                switch (windowType) {
                case 0:
                    itfMesMngSetFlagBits(handle, ITF_MES_OPEN_WITH_MESSAGE);
                    break;
                case 1:
                    handle = itfMesMngMeasureText(handle, argument, 0);
                    quarter = handle >> 4;
                    argument = quarter >> 1;
                    if (quarter < 0) {
                        argument = (quarter + 1) >> 1;
                    }
                    itfMesMngSetRowPosition(window->handle, (0x140 - argument) * 0x10, 0x8a0);
                    break;
                case 2:
                    handle = itfMesMngMeasureText(handle, argument, 0);
                    quarter = handle >> 4;
                    argument = quarter >> 1;
                    if (quarter < 0) {
                        argument = (quarter + 1) >> 1;
                    }
                    itfMesMngSetRowPosition(window->handle, (0x140 - argument) * 0x10, 0x5f0);
                    break;
                }
                itfMesMngRequestMessage(window->handle, window->pendingArgs[0], 0);
                itfMesMngSetChoiceState(window->handle, -1);
                window->requestState = 2;
            } else {
                window->requestState = 3;
            }
            break;
        case EVT_MESSAGE_REQUEST_WAIT_MESSAGE:
            status = itfMesMngGetRowState(handle);
            if (status < 0) {
                window->requestState = 3;
            }
            break;
        case EVT_MESSAGE_REQUEST_REQUEST_CHOICE:
            if (window->pendingArgs[1] >= 0) {
                itfMesMngSetChoiceCursor(handle, 0);
                itfMesMngOpenChoice(handle, window->pendingArgs[1]);
                window->requestState = 4;
            } else {
                window->requestState = 5;
            }
            break;
        case EVT_MESSAGE_REQUEST_WAIT_CHOICE:
            status = itfMesMngGetChoiceState(handle);
            if (status < 0) {
                selection = itfMesMngGetChoiceCursorAlt(handle);
                handle = window->pendingArgs[2];
                if (handle >= 0 && handle < 10) {
                    evtSetCutFlag(handle, selection);
                }
                window->result = selection;
                window->requestState = 5;
            }
            break;
        case EVT_MESSAGE_REQUEST_FINISH:
            if (evtMessageWindowOpenTest(window) != 0 && window->requestState != 0) {
                itfMesMngSetRowState(handle, 0);
                itfMesMngCloseWindow(handle);
                itfMesMngReleaseRowText(handle, 0);
                itfMesMngClearFlagBits(handle, ITF_MES_AUTO_END);
                itfMesMngClearFlagBits(handle, ITF_MES_NO_MARKER);
                itfMesMngSetRowState(handle, 1);
                window->requestState = 0;
            }
            break;
        }
    }
}

// FUN_0039F6E0
s32 evtMessageWindowIsDone(EvtMessageWindow* window)
{
  if (evtMessageWindowOpenTest(window) == 0) {
    return 1;
  }
  return window->requestState == 0;
}
// FUN_0039F710
s32 evtMessageWindowRecordCount(EvtMessageWindow* window)
{
  if (evtMessageWindowOpenTest(window) == 0) {
    return 0;
  }
  return itfMesMngGetRecordCount(window->handle);
}
// FUN_0039F750
u32 evtMessageWindowGetRecordKind(EvtMessageWindow* window, u32 recordIndex)
{
    if (!evtMessageWindowOpenTest(window)) {
        K_Assert("mt_evtMessage.c", 0x15f);
    }
    return itfMesMngGetRecordKind(window->handle, recordIndex);
}
// FUN_0039F7C0
void evtMessageWindowSetHiddenMask(EvtMessageWindow* window, u32 hiddenMask)
{
    if (evtMessageWindowOpenTest(window)) {
        itfMesMngSetChoiceHiddenMask(window->handle, hiddenMask);
    }
}
// FUN_0039F800
s32 evtMessageWindowGetResult(EvtMessageWindow* window)
{
    if (!evtMessageWindowOpenTest(window)) {
        K_Assert("mt_evtMessage.c", 0x173);
    }
    return window->result;
}
/* Polls the card-effect texture loads; true when all textures arrived. */
// FUN_0039F850
u32 evtMessageCardTexturesReady(EvtMessageWork* work)
{
  u32 ready;
  s32 i;
  s32 j;
  u32 state;
  RwTexture* texture;
  RwTexture** load;
  struct HSfdAsyncEntry** source;

  for (i = 0; i < work->loadCount; i++) {
    load = &work->textures[i];
    if (*load == NULL) {
      source = &work->textureRequests[i];
      texture = hsfdAsyncTakeResult(*source, &state, NULL);
      if (state == 1) {
        *load = texture;
        *source = NULL;
      }
    }
  }
  ready = 1;
  for (j = 0; j < work->loadCount; j++) {
    load = &work->textures[j];
    if (*load == NULL) {
      ready = 0;
      break;
    }
  }
  if (ready == 1) {
    return 1;
  }
  return 0;
}
/* measured: default nd 12 -> nd 0 with opt_loop_invariants on. */
#pragma push
#pragma opt_loop_invariants on
/* Saves animation speed and enabled state of every scene character / NPC model before the card effect freezes them. */
// FUN_0039F950
void evtMessageSaveSceneModelStates(EvtMessageWork* work)
{
    Resrc* nodeA;
    Resrc* nodeB;
    ResrcModelChar* resA;
    ResrcModelChar* resB;
    s32 count;
    s32 index;

    nodeA = MT_Scene_GetResListHead(RESRC_TYPE_MODELCHAR);
    count = 0;
    index = 0;
    while (nodeA != NULL) {
        count++;
        nodeA = nodeA->next;
    }
    for (nodeB = MT_Scene_GetResListHead(RESRC_TYPE_MODELNPC); nodeB != NULL; nodeB = nodeB->next) {
        count++;
    }
    if (count != 0) {
        work->resStates = RwMalloc(count * sizeof(EvtMessageResState), 0x40000);
        for (resA = (ResrcModelChar*)MT_Scene_GetResListHead(RESRC_TYPE_MODELCHAR); resA != NULL; resA = (ResrcModelChar*)resA->base.next) {
            work->resStates[index].mdl = resA->mdl;
            work->resStates[index].enabled = MT_Scene_IsResEnabled(&resA->base);
            work->resStates[index].animSpeed = resA->mdl->animSlots[0].anim.speed;
            work->resStates[index].res = resA;
            index++;
        }
        for (resB = (ResrcModelChar*)MT_Scene_GetResListHead(RESRC_TYPE_MODELNPC); resB != NULL; resB = (ResrcModelChar*)resB->base.next) {
            work->resStates[index].mdl = resB->mdl;
            work->resStates[index].enabled = MT_Scene_IsResEnabled(&resB->base);
            work->resStates[index].animSpeed = resB->mdl->animSlots[0].anim.speed;
            work->resStates[index].res = resB;
            index++;
        }
        work->sceneResourceCount = count;
    }
}
#pragma pop
// FUN_0039FB10
void evtMessageFreezeSceneModels(void)
{
  ResrcModelChar* res;
  f32 speed;

  MT_Scene_GetResListHead(RESRC_TYPE_MODELCHAR);
  for (res = (ResrcModelChar *)MT_Scene_GetResListHead(RESRC_TYPE_MODELCHAR); res != NULL; res = (ResrcModelChar *)res->base.next) {
    speed = 0.0f;
    mdlAnimSetSpeed(res->mdl, 0, speed);
    MT_Scene_SetResPausedById(res->base.resTypeId,1);
  }
  for (res = (ResrcModelChar *)MT_Scene_GetResListHead(RESRC_TYPE_MODELNPC); res != NULL; res = (ResrcModelChar *)res->base.next) {
    speed = 0.0f;
    mdlAnimSetSpeed(res->mdl, 0, speed);
    MT_Scene_SetResPausedById(res->base.resTypeId,1);
  }
  return;
}

/* Draws the card split in two halves moving apart. */
// Provisional name: 'CardSplit': the two card halves moving apart, never ran (the card effect branch)
// FUN_0039FBD0
void evtMessageDrawCardSplit(EvtMessageWork* work)
{
    EvtMessageCard* card = &work->card;
    RwRGBA color = { 128, 128, 128, 255 };
    RwV2d positions[4] = { {32.0f, 32.0f}, {132.0f, 32.0f}, {32.0f, 132.0f}, {132.0f, 132.0f} };
    RwV2d uv[4] = { {0.0f, 0.0f}, {1.0f, 0.0f}, {0.0f, 1.0f}, {1.0f, 1.0f} };
    RwV3d splitDirection;
    f32 dx;
    f32 dy;
    f32 halfWidth;
    f32 left;
    f32 right;
    s32 i;

    color = card->tint;
    color.a = card->alpha;
    splitDirection.x = 127.0f;
    splitDirection.y = -130.0f;
    splitDirection.z = 0.0f;
    RwV3dNormalize(&splitDirection, &splitDirection);
    dx = (f32)((50.0f * splitDirection.x) * (1.0 - cos(3.1415927f * ((f32)card->splitAngle / 180.0f))));
    dy = (f32)((50.0f * splitDirection.y) * (1.0 - cos(3.1415927f * ((f32)card->splitAngle / 180.0f))));

    halfWidth = 127.0f;
    halfWidth /= 2.0f;
    left = 320.0f - halfWidth;
    positions[0].x = left;
    positions[0].y = 96.0f;
    right = 320.0f + halfWidth;
    positions[1].x = right;
    positions[1].y = 96.0f;
    positions[2].x = left;
    positions[2].y = 243.0f;
    positions[3].x = right;
    positions[3].y = 113.0f;
    for (i = 0; i < 4; i++) {
        RwV2d* corner = &positions[i];
        corner->x += dx;
        corner->y += dy;
    }
    uv[0].x = 0.0f;
    uv[0].y = 0.0f;
    uv[1].x = 1.0f;
    uv[1].y = 0.0f;
    uv[2].x = 0.0f;
    uv[2].y = 0.57421875f;
    uv[3].x = 1.0f;
    uv[3].y = 0.06640625f;
    evtDrawTexturedQuad2D(positions, uv, work->textures[1], &color, 10.0f, 40.0f);

    halfWidth = 127.0f;
    halfWidth /= 2.0f;
    left = 320.0f - halfWidth;
    positions[0].x = left;
    positions[0].y = 243.0f;
    right = 320.0f + halfWidth;
    positions[1].x = right;
    positions[1].y = 113.0f;
    positions[2].x = left;
    positions[2].y = 260.0f;
    positions[3].x = right;
    positions[3].y = 260.0f;
    for (i = 0; i < 4; i++) {
        RwV2d* corner = &positions[i];
        corner->x -= dx;
        corner->y -= dy;
    }
    uv[0].x = 0.0f;
    uv[0].y = 0.57421875f;
    uv[1].x = 1.0f;
    uv[1].y = 0.06640625f;
    uv[2].x = 0.0f;
    uv[2].y = 0.63671875f;
    uv[3].x = 1.0f;
    uv[3].y = 0.63671875f;
    evtDrawTexturedQuad2D(positions, uv, work->textures[1], &color, 9.0f, 40.0f);
}

extern RwRGBA sEvtMessageCardColor;

/* Draws one card face with the turning (flip) animation and advances its angle. */
// FUN_0039FFC0
void evtMessageDrawCardFlip(EvtMessageWork* work, f32* angle, s32 frame, u32* texture)
{
    f32 position[2];
    f32 size[2];
    EvtMessageCard* card = &work->card;
    f32 uv0[2];
    f32 uv1[2];
    RwRGBA color;
    f32 flip;
    f32 scale;

    color = sEvtMessageCardColor;
    flip = (f32)sin(3.1415927f * (*angle / 180.0f));
    scale = 1.0f + flip / 4.0f;
    size[0] = (f32)((127.0f * scale) * sin(3.1415927f * ((card->angle - 90.0f) / 180.0f)));
    size[1] = 164.0f * scale;
    position[0] = 320.0f - size[0] / 2.0f;
    position[1] = 178.0f - size[1] / 2.0f;
    uv0[0] = 0.0f;
    uv0[1] = 0.0f;
    uv1[0] = 1.0f;
    uv1[1] = 0.640625f;
    color.a = (u8)(128.0f * (1.0f - flip));
    evtDrawTexturedRect2D(position, size, uv0, uv1, texture, &color, 4.0f, card->depth, 0);
    *angle = 1.6363636f * frame;
}
/* measured: evtMessageUpdateCardEffDrawProcTask opt_loop_invariants on: nd 2 -> 0 (the flipFrame address is formed turn + i * 4 once per iteration). */
#pragma push
#pragma opt_loop_invariants on
/* While shown, draw the screen dimmer and the Social Link card. A nonzero splitAngle draws the halves instead of
 * the normal turn. Otherwise draw the back below 90 degrees or the Arcana face at and above 90, and advance any
 * active flip. Always continue. */
// FUN_003A0220
void* evtMessageUpdateCardEffDrawProcTask(KwlnTask* task)
{
    static f32 sCardTime;
    EvtMessageWork* work = (EvtMessageWork*)task->workData;
    EvtMessageCard* card = &work->card;
    RwRGBA color = { 255, 255, 255, 255 };
    RwV2d position;
    RwV2d drawSize;
    RwV2d uv0;
    RwV2d uv1;
    f32 cardWidth = 127.0f;
    EvtMessageCard* turn;
    s32 i;

    sCardTime += 0.5f;
    if (card->shown != 0) {
        RwV2d origin = { 0.0f, 0.0f };
        RwV2d screenSize = { 640.0f, 448.0f };
        RwRGBA fadeColor = { 0, 0, 0, 255 };

        fadeColor.a = card->slide;
        evtDrawRect2D(100.0f, &origin, &screenSize, &fadeColor);
        color = card->tint;
        color.a = card->alpha;
        if ((f32)card->splitAngle == 0.0f) {
            uv0.x = 0.0f;
            uv0.y = 0.0f;
            uv1.x = 1.0f;
            uv1.y = 0.640625f;
            if (card->angle < 90.0f) {
                drawSize.x = (f32)(cardWidth * cos(3.1415927f * (card->angle / 180.0f)));
                drawSize.y = 164.0f;
                position.x = 320.0f - drawSize.x / 2.0f;
                position.y = 96.0f;
                evtDrawTexturedRect2D(&position.x, &drawSize.x, &uv0.x, &uv1.x, (u32*)work->textures[0], &color, 5.0f, card->depth, 0);
            } else {
                drawSize.x = (f32)(cardWidth * sin(3.1415927f * ((card->angle - 90.0f) / 180.0f)));
                drawSize.y = 164.0f;
                position.x = 320.0f - drawSize.x / 2.0f;
                position.y = 96.0f;
                evtDrawTexturedRect2D(&position.x, &drawSize.x, &uv0.x, &uv1.x, (u32*)work->textures[1], &color, 5.0f, card->depth, 0);
            }
            turn = &work->card;
            for (i = 0; i < 1; i++) {
                if (turn->flipFrame[i] > 0) {
                    turn->flipFrame[i]++;
                }
                if (turn->flipFrame[i] > 0x37) {
                    if (turn->flag3c == 1) {
                        turn->flipFrame[i] = 0;
                    } else {
                        turn->flipFrame[i] = 1;
                    }
                }
                if (turn->flipFrame[i] > 0) {
                    evtMessageDrawCardFlip(work, &turn->flipAngle[i], turn->flipFrame[i], (u32*)work->textures[1]);
                }
            }
        } else {
            evtMessageDrawCardSplit(work);
        }
    }
    return KWLNTASK_CONTINUE;
}
#pragma pop
/* The card effect's scene effect: the camera's world matrix places it 800 units ahead and 240 (85 for kind 3) units below the view,
 * facing the camera's rotation; kind 6 clears the effect colour's alpha. */
// Provisional name: 'CardSceneEffect': the EPL effect created in front of the camera is the card effect's; the debug print of camera / light vectors is incidental
// FUN_003A05B0
void evtMessageCreateCardSceneEffect(EvtMessageWork* work, s32 kind)
{
    RwRGBA colorIn;
    RwRGBA colorOut;
    RwV3d direction;
    RwV3d up;
    RwV3d position;
    RwV3d target;
    RwV3d scratch;
    RwV3d rotation;
    RwMatrix camera;
    ResrcEffect* effect;
    u16* effectId;
    void* source;
    u16* resourceIds;

    source = work->effectFiles[kind];
    if (source != NULL) {
        resourceIds = work->resIds;
        effectId = &resourceIds[kind];
        *effectId = MT_Scene_CreateResType06((u16)(kind + 250), source, 1);
        camera = *RwFrameGetLTM((RwFrame*)kwlnGetMainCamera()->object.object.parent);
        direction = camera.at;
        up = camera.up;
        position = camera.pos;
        RwV3dNormalize(&direction, &direction);
        target.x = position.x + direction.x * 800.0f;
        target.y = position.y + direction.y * 800.0f;
        target.z = position.z + direction.z * 800.0f;
        printf("cp =%f %f %f  sp= %f %f %f d =%f %f %f\n", position.x, position.y, position.z, target.x, target.y, target.z,
               target.x - position.x, target.y - position.y, target.z - position.z);
        switch (kind) {
        case 3:
            target.x -= up.x * 85.0f;
            target.y -= up.y * 85.0f;
            target.z -= up.z * 85.0f;
            break;
        default:
            target.x -= up.x * 240.0f;
            target.y -= up.y * 240.0f;
            target.z -= up.z * 240.0f;
            break;
        }
        MT_Scene_MatrixToPlacement(&camera, &rotation, &scratch);
        MT_Scene_SetResPlacement(*effectId, &target, &rotation);
        switch (kind) {
        case 6:
            effect = (ResrcEffect*)MT_Scene_GetRes(*effectId);
            mdlEffectGetPackedColor(effect->handle, &colorIn);
            colorOut = colorIn;
            colorOut.a = 0;
            mdlEffectSetPackedColor(effect->handle, &colorOut);
            break;
        }
        MT_Scene_SetResActiveById(*effectId, 1);
    }
}
/* measured: evtMessageAttachSceneEffect nd 320 -> 0; keep creation and placement slot lookups separate. */
#pragma push
#pragma opt_common_subs off
/* Creates the EPL scene effect for `slot` and attaches it to the scene actor `actorId` of the card effect, then
 * enables it. */
// FUN_003A0960
void evtMessageAttachSceneEffect(EvtMessageWork *work, s32 slot, u16 actorId)
{
    Resrc *actor;
    void* source;
    u16 *effectId;

    source = work->effectFiles[slot];
    if (source != NULL) {
        u16 *resourceIds = work->resIds;
        effectId = &resourceIds[slot];
        *effectId = MT_Scene_CreateResType06((u16)(slot + 250), source, 0);
        actor = MT_Scene_GetRes(actorId);
        {
            RwV3d position = {0};
            if (actor != NULL) {
                u16 *placementIds;
                switch (RESRC_GET_TYPE(actor->resTypeId)) {
                case RESRC_TYPE_MODELCHAR:
                    /* The character path looks up the model matrix before checking the attachment. */
                    mdlGetMatrix(((ResrcModelChar *)actor)->mdl);
                    if (!mdlGetHelperPosition(((ResrcModelChar *)actor)->mdl, 2, &position)) {
                        position = mdlGetMatrix(((ResrcModelChar *)actor)->mdl)->pos;
                        position.y += 175.0f;
                    }
                    break;
                case RESRC_TYPE_MODELNPC:
                    if (!mdlGetHelperPosition(((ResrcModelNpc *)actor)->mdl, 2, &position)) {
                        position = mdlGetMatrix(((ResrcModelNpc *)actor)->mdl)->pos;
                        position.y += 175.0f;
                    }
                    break;
                }
                placementIds = work->resIds;
                effectId = &placementIds[slot];
                MT_Scene_SetResPlacement(*effectId, &position, NULL);
                MT_Scene_SetResActiveById(*effectId, 1);
            }
        }
    }
}
#pragma pop

/* Runs the card effect's acknowledgement text windows; true when the last one is done. */
// Provisional name: 'CardDialog': the dialog / effect boundary of the card effect's text windows
// FUN_003A0B50
u32 evtMessageUpdateCardDialog(EvtMessageWork* work)
{
  s32 messageIndex;
  u32* dialogPhase = &work->card.dialogPhase;

  switch (*dialogPhase) {
  case 0:
    switch (work->kind) {
    case 0:
      *dialogPhase = 1;
      break;
    case 1:
      if (FUN_0016dba0(work->eventNo) == SOCIAL_LINK_MAX_LEVEL) {
        *dialogPhase = 7;
      }
      else {
        *dialogPhase = 3;
      }
      break;
    case EVT_CARD_KIND_REVERSE:
    case EVT_CARD_KIND_HAMETU:
      *dialogPhase = 0xf;
      break;
    }
    break;
  case 1:
    evtMessageWindowRequest(&work->windowB, 1, -1, -1);
    *dialogPhase = 2;
    break;
  case 2:
    if (evtMessageWindowIsDone(&work->windowB) == 1) {
      *dialogPhase = 0xf;
    }
    break;
  case 3:
    evtMessageWindowRequest(&work->windowB, 2, -1, -1);
    *dialogPhase = 4;
    break;
  case 4:
    if (evtMessageWindowIsDone(&work->windowB) == 1) {
      *dialogPhase = 5;
    }
    break;
  case 5:
    evtMessageWindowRequest(&work->windowB, 3, -1, -1);
    *dialogPhase = 6;
    break;
  case 6:
    if (evtMessageWindowIsDone(&work->windowB) == 1) {
      *dialogPhase = 0xf;
    }
    break;
  case 7:
    evtMessageWindowRequest(&work->windowB, 4, -1, -1);
    *dialogPhase = 8;
    break;
  case 8:
    if (evtMessageWindowIsDone(&work->windowB) == 1) {
      *dialogPhase = 9;
    }
    break;
  case 9:
    evtMessageWindowRequest(&work->windowB, 5, -1, -1);
    *dialogPhase = 10;
    break;
  case 10:
    if (evtMessageWindowIsDone(&work->windowB) == 1) {
      *dialogPhase = 0xb;
    }
    break;
  case 0xb:
    messageIndex = work->eventNo * 2 + 6;
    evtMessageWindowRequest(&work->windowB, messageIndex, -1, -1);
    *dialogPhase = 0xc;
    break;
  case 0xc:
    if (evtMessageWindowIsDone(&work->windowB) == 1) {
      *dialogPhase = 0xd;
    }
    break;
  case 0xd:
    messageIndex = work->eventNo * 2 + 7;
    evtMessageWindowRequest(&work->windowB, messageIndex, -1, -1);
    *dialogPhase = 0xe;
    break;
  case 0xe:
    if (evtMessageWindowIsDone(&work->windowB) == 1) {
      *dialogPhase = 0xf;
    }
    break;
  case 0xf:
    return 1;
  }
  return 0;
}
