#include "temporary.h"
#include "include_asm.h"
#include "Event/mt_evtMessage.h"
#include "h_cdvd.h"
#include "rw/rwcore.h"
#include "Scene/resrcManager.h"
#include "Scene/mt_scene.h"
#include "Kernel/Kwln/kwlnTask.h"

#include "Kernel/Kwln/kwlnTask.h"
#include "Camp/_h_camp_persona.h"
#include "Event/mt_misc.h"
#include "Graphics/Model/mdlManager.h"
#include "Graphics/Model/mdlEffect.h"
#include "Main/g_data.h"
#include "h_sfd_async.h"
#include "h_snd.h"
#include "Main/datSocialLink.h"
#include "hsndIds.h"
#include "Event/mt_evtIds.h"

// Message work helpers defined in this unit.

extern void MT_Scene_DestroyRes(u16 resTypeId);

#ifndef CONCAT44
#define CONCAT44(hi,lo) ((((u64)(hi)) << 32) | (u32)(lo))
#endif

/* Region 0x390000-0x3CFFFF recovered prototypes */
void evtMessageWindowSetNumberArg(EvtMessageWindow* window, s32 slot, s32 value);
void evtMessageWindowSetLinkTitleArg(EvtMessageWindow* window, u32 slot, s32 socialLink);
void evtMessageWindowSetLinkArcanaNameArg(EvtMessageWindow* window, s32 slot, s32 socialLink);
void evtMessageWindowSetLinkRankTitleArg(EvtMessageWindow* window, s32 slot, s32 socialLink, s32 rank);
void evtMessageWindowSetUltimatePersonaNameArg(EvtMessageWindow* window, s32 slot, s32 socialLink);
s32 evtMessageWindowGetResult(EvtMessageWindow* window);
void* evtCardEffectUpdateTask(KwlnTask* task);
void* evtCardEffectUpdateEffTask(KwlnTask* task);
void* evtMessageUpdateCardEffDrawProcTask(KwlnTask* task);
void evtMessageCreateCardSceneEffect(EvtMessageWork* work, s32 kind);
u32 evtMessageUpdateCardDialog(EvtMessageWork* work);
u32 evtMessagePollCardTextures(EvtMessageWork* work);
void evtMessageFreezeSceneModels(void);
extern u32 mtMiscRequestBgm(s16 cueId);
void evtCardEffectDestroyTask(KwlnTask* task);

/* Region call-cast macros */

/* Card effect task: steps the card through its phases (fade in, flip, split, fade out) and mirrors the card alpha on the scene effect. */
// FUN_003A0E90
void* evtCardEffectUpdateEffTask(KwlnTask* task)
{
  EvtMessageWork* work;
  EvtMessageCard* card;
  EvtMessageWindow* window;
  Resrc* res;
  s32 i;
  f32 speed;
  EvtMessageResState* entry;

  work = task->workData;
  card = &work->card;
  window = &work->windowA;
  switch (card->phase) {
  case 0:
    kwlnTaskCreate(task, "CardEff DrawProc", KWLN_PRIO_2D_DRAW_BEGIN_PLUS_11, evtMessageUpdateCardEffDrawProcTask, NULL, work);
    card->phase = 1;
    break;
  case 1:
    work->textureFileRequests[0] = H_Cdvd_Request("event/sys/arc_back.tmx", 0);
    card->phase = 2;
    break;
  case EVT_CARD_PHASE_LOAD_BACK_TEXTURE:
    if (H_Cdvd_IsFileLoaded(work->textureFileRequests[0]) == 1) {
      work->textureRequests[0] = hsfdAsyncRequest(HSFD_ASYNC_TEXTURE, "event/sys/arc_back.tmx", 0, 0, 0, 0, 0, 0, 0, 0, __FILE__, 0x340);
      work->loadCount = 1;
      card->phase = 3;
    }
    break;
  case EVT_CARD_PHASE_REQUEST_ARCANA: {
    char path[0x40];

    sprintf(path, "event/sys/arc_c%03d.tmx", datGetSocialLinkArcana(work->socialLinkId));
    work->textureFileRequests[1] = H_Cdvd_Request(path, 0);
    card->phase = 4;
    break;
  }
  case EVT_CARD_PHASE_LOAD_ARCANA_TEXTURE: {
    char path[0x40];

    if (H_Cdvd_IsFileLoaded(work->textureFileRequests[1]) == 1) {
      sprintf(path, "event/sys/arc_c%03d.tmx", datGetSocialLinkArcana(work->socialLinkId));
      work->textureRequests[1] = hsfdAsyncRequest(HSFD_ASYNC_TEXTURE, path, 0, 0, 0, 0, 0, 0, 0, 0, __FILE__, 0x353);
      work->loadCount = 2;
      card->phase = 5;
    }
    break;
  }
  case EVT_CARD_PHASE_WAIT_TEXTURES:
    if (evtMessagePollCardTextures(work) == 1) {
      card->tint.g = 0xff;
      card->tint.b = 0xff;
      card->tint.r = 0xff;
      card->tint.a = 0;
      switch (work->kind) {
      case 0:
      case 1:
        card->phase = 6;
        break;
      case EVT_CARD_KIND_REVERSE:
      case EVT_CARD_KIND_HAMETU:
        card->phase = 10;
        break;
      }
      switch (work->kind) {
      case 0:
      case 1:
        if (datGetSocialLinkLevel(work->socialLinkId) == SOCIAL_LINK_MAX_LEVEL) {
          mtMiscRequestBgm(0x2e);
        } else {
          mtMiscRequestBgm(0x56);
        }
        break;
      case EVT_CARD_KIND_REVERSE:
        mtMiscRequestBgm(0x27);
        break;
      case EVT_CARD_KIND_HAMETU:
        mtMiscRequestBgm(0x27);
        break;
      }
      card->shown = 1;
    }
    break;
  case EVT_CARD_PHASE_OPEN_INTRO:
    evtMessageWindowRequest(window, 0, -1, -1);
    card->phase = 7;
    break;
  case EVT_CARD_PHASE_ADVANCE_TO_FLASH:
    card->phase = 10;
    break;
  case EVT_CARD_PHASE_ALT_PRE_FLASH:
    card->phase = 9;
    break;
  case EVT_CARD_PHASE_ALT_ADVANCE_TO_FLASH:
    card->phase = 10;
    break;
  case EVT_CARD_PHASE_FLASH:
    evtMessageCreateCardSceneEffect(work, EVT_CARD_FX_FLASH);
    H_Snd_PlaySeCue(HSND_BANK_SPU_BSE, 0, 2, HSND_BSE_PERSONA_CHANGE_OR_ARCANA_CARD);
    card->dimmerAlpha = 0;
    card->phase = 11;
    break;
  case EVT_CARD_PHASE_DIM_BACKGROUND:
    card->dimmerAlpha += 4;
    if (card->dimmerAlpha > 0x80) {
      card->dimmerAlpha = 0x80;
      evtMessageFreezeSceneModels();
      if (evtMessageWindowIsDone(window) == 1) {
        card->phase = 13;
        evtPMCounterStart(&card->timer, 0);
      }
    }
    break;
  case EVT_CARD_PHASE_SET_INITIAL_ANGLE:
    switch (work->kind) {
    case 0:
      card->angle = 0.0f;
      break;
    case 1:
    case EVT_CARD_KIND_REVERSE:
    case EVT_CARD_KIND_HAMETU:
      card->angle = 180.0f;
      break;
    }
    card->phase = 12;
    break;
  case EVT_CARD_PHASE_START_REVEAL:
    if (evtPMCounterStep(&card->timer) != 0) {
      mtMiscPlayOrStopEventAdx(0, 0x1f5, EVT_ADXSE_CHANNEL_SECH1);
      evtMessageCreateCardSceneEffect(work, 0);
      evtMessageCreateCardSceneEffect(work, EVT_CARD_FX_CMY06_01);
      evtPMCounterStart(&card->timer, 0x1e);
      card->phase = 14;
    }
    break;
  case EVT_CARD_PHASE_FADE_IN:
    if (evtPMCounterStep(&card->timer) != 0) {
      card->alpha += 3;
      if (card->alpha > 0xff) {
        card->alpha = 0xff;
        switch (work->kind) {
        case 0:
          mtMiscPlayOrStopEventAdx(0, 0xb0, HSND_CHANNEL_EVENT_ADX);
          card->phase = 15;
          break;
        case 1:
          card->flipFrame[0] = 1;
          card->phase = 19;
          break;
        case EVT_CARD_KIND_REVERSE:
        case EVT_CARD_KIND_HAMETU:
          card->phase = 19;
          break;
        }
      }
    }
    break;
  case EVT_CARD_PHASE_TURN_TO_90:
    card->angle += 8.0f;
    if (!(card->angle <= 90.0f)) {
      card->angle = 90.0f;
      card->phase = 16;
    }
    break;
  case EVT_CARD_PHASE_TURN_TO_180:
    card->angle += 4.0f;
    if (!(card->angle < 180.0f)) {
      card->angle = 180.0f;
      evtMessageCreateCardSceneEffect(work, 1);
      card->flipFrame[0] = 1;
      evtPMCounterStart(&card->timer, 20);
      card->phase = 17;
    }
    break;
  case EVT_CARD_PHASE_WAIT_TURN:
    if (evtPMCounterStep(&card->timer) != 0) {
      card->phase = 19;
    }
    break;
  case EVT_CARD_PHASE_CARD_DIALOG:
    if (evtMessageUpdateCardDialog(work) == 1) {
      card->phase = 20;
    }
    break;
  case EVT_CARD_PHASE_SELECT_OUTCOME:
    switch (work->kind) {
    case 0:
      card->phase = 26;
      break;
    case 1:
      card->phase = 26;
      break;
    case EVT_CARD_KIND_REVERSE:
      card->phase = 21;
      mtMiscPlayOrStopEventAdx(0, 0x1f6, HSND_CHANNEL_EVENT_ADX);
      break;
    case EVT_CARD_KIND_HAMETU:
      card->phase = 23;
      break;
    }
    break;
  case EVT_CARD_PHASE_REVERSE_TINT:
    if (card->tint.g > 20) {
      card->tint.g -= 6;
      card->tint.b = card->tint.g;
    } else {
      card->tint.g = 14;
      card->tint.b = card->tint.g;
    }
    if (card->tint.g < 160) {
      card->rotationZDegrees += 12.0f;
      if (!(card->rotationZDegrees < 180.0f)) {
        card->rotationZDegrees = 180.0f;
      }
    }
    if (card->tint.g == 14 && !(card->rotationZDegrees < 180.0f)) {
      evtPMCounterStart(&card->timer, 30);
      card->phase = 26;
    }
    break;
  case EVT_CARD_PHASE_ROTATE_ONLY:
    if (evtPMCounterStep(&card->timer) != 0) {
      card->rotationZDegrees += 12.0f;
      if (!(card->rotationZDegrees < 180.0f)) {
        card->rotationZDegrees = 180.0f;
        evtPMCounterStart(&card->timer, 10);
        card->phase = 26;
      }
    }
    break;
  case EVT_CARD_PHASE_START_BREAK:
    if (evtPMCounterStep(&card->timer) != 0) {
      mtMiscPlayOrStopEventAdx(0, 0x1f8, HSND_CHANNEL_EVENT_ADX);
      evtMessageCreateCardSceneEffect(work, EVT_CARD_FX_CMY04_06);
      card->phase = 24;
    }
    break;
  case EVT_CARD_PHASE_SPLIT:
    card->splitAngle += 16;
    if (card->splitAngle >= 180) {
      card->splitAngle = 180;
      card->phase = 25;
    }
    break;
  case EVT_CARD_PHASE_FADE_BROKEN:
    card->alpha -= 4;
    if (card->alpha < 0) {
      card->alpha = 0;
      evtPMCounterStart(&card->timer, 20);
      card->phase = 32;
    }
    break;
  case EVT_CARD_PHASE_START_FADE_OUT:
    if (evtPMCounterStep(&card->timer) != 0) {
      switch (work->kind) {
      case 0:
      case 1:
        mtMiscPlayOrStopEventAdx(0, 0x1f5, EVT_ADXSE_CHANNEL_SECH1);
        evtMessageCreateCardSceneEffect(work, EVT_CARD_FX_CMY01_02_SECOND);
        break;
      case EVT_CARD_KIND_REVERSE:
      case EVT_CARD_KIND_HAMETU:
        break;
      }
      card->flag3c = 1;
      card->phase = 27;
    }
    break;
  case EVT_CARD_PHASE_FADE_OUT:
    card->alpha -= 4;
    if (card->alpha <= 0) {
      card->alpha = 0;
      switch (work->kind) {
      case 0:
      case 1:
        card->phase = 28;
        break;
      case EVT_CARD_KIND_REVERSE:
      case EVT_CARD_KIND_HAMETU:
        card->phase = 32;
        break;
      }
    }
    break;
  case EVT_CARD_PHASE_ATTACH_ACTOR_FX:
    evtMessageAttachSceneEffect(work, 4, work->actorId);
    mtMiscPlayOrStopEventAdx(0, 3, HSND_CHANNEL_EVENT_ADX);
    evtPMCounterStart(&card->timer, 60);
    card->phase = 29;
    break;
  case EVT_CARD_PHASE_WAIT_ACTOR_FX:
    if (evtPMCounterStep(&card->timer) != 0) {
      card->phase = 32;
    }
    break;
  case EVT_CARD_PHASE_ADVANCE_TO_SLIDE_OUT:
    card->phase = 31;
    break;
  case EVT_CARD_PHASE_RESTORE_BACKGROUND:
    if (card->dimmerAlpha < 4) {
      card->dimmerAlpha = 0;
      card->phase = 34;
      if (work->resStates != NULL) {
        for (i = 0; i < work->sceneResourceCount; i++) {
          entry = work->resStates;
          entry += i;
          speed = entry->animSpeed;
          if (entry->wasPaused == 0) {
            MT_Scene_SetResPaused(&entry->res->base, 0);
          }
          entry = &work->resStates[i];
          mdlAnimSetSpeed(entry->mdl, 0, speed);
        }
      }
      evtPMCounterStart(&card->timer, 20);
    } else {
      card->dimmerAlpha -= 2;
    }
    break;
  case EVT_CARD_PHASE_SHOW_RESULT:
    switch (work->kind) {
    case 0:
      evtMessageWindowRequest(window, 2, -1, -1);
      break;
    case 1:
      if (datGetSocialLinkLevel(work->socialLinkId) == SOCIAL_LINK_MAX_LEVEL) {
        evtMessageWindowRequest(window, 4, -1, -1);
      } else {
        evtMessageWindowRequest(window, 3, -1, -1);
      }
      break;
    case EVT_CARD_KIND_REVERSE:
      evtMessageWindowRequest(window, 5, -1, -1);
      break;
    case EVT_CARD_KIND_HAMETU:
      evtMessageWindowRequest(window, 6, -1, -1);
      break;
    }
    card->phase = 33;
    break;
  case EVT_CARD_PHASE_WAIT_RESULT:
    if (evtMessageWindowIsDone(window) == 1) {
      card->phase = 30;
    }
    break;
  case EVT_CARD_PHASE_START_END_DELAY:
    evtPMCounterStart(&card->timer, 5);
    card->phase = 35;
    break;
  case EVT_CARD_PHASE_RESTORE_AUDIO_STOP:
    if (evtPMCounterStep(&card->timer) != 0) {
      if (work->savedBgmId != -1) {
        mtMiscRequestBgm(work->savedBgmId);
      } else {
        H_Snd_StopBgm();
      }
      return KWLNTASK_STOP;
    }
    break;
  }
  res = MT_Scene_GetRes(work->resIds[6]);
  if (res != NULL) {
    ResrcEffect* effect = (ResrcEffect*)res;
    RwRGBA packed;
    RwRGBA color;

    mdlEffectGetPackedColor(effect->handle, &packed);
    color = packed;
    color.a = card->alpha / 2;
    mdlEffectSetPackedColor(effect->handle, &color);
  }
  evtMessageWindowUpdate(window);
  evtMessageWindowUpdate(&work->windowB);
  return KWLNTASK_CONTINUE;
}
/* Update callback of the "Card Effect" task, a phase machine: loads cardeff.pak / .bmd and the arcana card textures,
 * opens the two message windows (card text and arcana text), loads the CMY*.EPL / FLASH.EPL effect files, then
 * creates the "CardEff" child task (evtCardEffectUpdateEffTask), waits for it to end and stops. */
// FUN_003A1C00
void* evtCardEffectUpdateTask(KwlnTask* task)
{
  EvtMessageWork* work;
  EvtMessageWindow* window;
  u32 fileSize;
  s8 arcana;
  u16 channel;
  s32 tmp;
  BmdHeader* data;
  KwlnTask* task90;

  work = task->workData;
  window = &work->windowA;

  switch (work->phase) {
  case 0:
    work->handle10 = H_Cdvd_Request("event/sys/cardeff.pak", 1);
    work->phase = 1;
    break;
  case 1:
    if (H_Cdvd_IsFileLoaded(work->handle10) == 1) {
      data = H_Cdvd_CacheFindFile("event/sys/cardeff.bmd", &fileSize);
      work->data5c = data;
      evtMessageWindowOpenType0(window,data);
      channel = H_Snd_GetCurrentBgm();
      work->savedBgmId = channel;
      evtMessageWindowSetLinkArcanaNameArg(window,0,(s16)work->socialLinkId);
      evtMessageWindowSetLinkTitleArg(window,2,(s16)work->socialLinkId);
      arcana = datGetSocialLinkLevel((s16)work->socialLinkId);
      if (arcana > 1) {
        evtMessageWindowSetLinkRankTitleArg(window,3,(s16)work->socialLinkId,arcana - 1);
      }
      if (arcana > 0) {
        evtMessageWindowSetLinkRankTitleArg(window,4,(s16)work->socialLinkId,arcana);
      }
      evtMessageWindowSetNumberArg(window,5,arcana);
      data = H_Cdvd_CacheFindFile("event/sys/arcana.bmd", &fileSize);
      evtMessageWindowOpenType1(&work->windowB,data);
      evtMessageWindowSetLinkArcanaNameArg(&work->windowB,0,(s16)work->socialLinkId);
      evtMessageWindowSetUltimatePersonaNameArg(&work->windowB,1,(s16)work->socialLinkId);
      work->effectFiles[0] = H_Cdvd_CacheFindFile("event/sys/CMY01_02.EPL", &fileSize);
      work->effectFiles[1] = H_Cdvd_CacheFindFile("event/sys/CMY02_01.EPL", &fileSize);
      work->effectFiles[2] = H_Cdvd_CacheFindFile("event/sys/CMY01_02.EPL", &fileSize);
      work->effectFiles[3] = H_Cdvd_CacheFindFile("event/sys/CMY04_06.EPL", &fileSize);
      work->effectFiles[4] = H_Cdvd_CacheFindFile("event/sys/CMY05_05.EPL", &fileSize);
      work->effectFiles[5] = H_Cdvd_CacheFindFile("event/sys/FLASH.EPL", &fileSize);
      work->effectFiles[6] = H_Cdvd_CacheFindFile("event/sys/CMY06_01.EPL", &fileSize);
      for (tmp = 0; tmp < 7; tmp = tmp + 1) {
        u16* entry = &work->resIds[tmp];
        *entry = 0;
      }
      work->phase = 2;
    }
    break;
  case EVT_CARD_TASK_CREATE_CARD_TASK:
    task90 = kwlnTaskCreate(task, "CardEff", KWLN_PRIO_EVENT_VIEWER_PLUS_1, evtCardEffectUpdateEffTask, NULL, work);
    evtMessageSaveSceneModelStates(work);
    work->task90 = task90;
    work->phase = 3;
    break;
  case EVT_CARD_TASK_WAIT_CARD_TASK:
    if (kwlnTaskExists(work->task90) == 0) {
      work->phase = 4;
    }
    break;
  case EVT_CARD_TASK_STOP:
    return KWLNTASK_STOP;
  }
  return 0;
}
/* Destroy callback of the "Card Effect" task. */
// FUN_003A1F30
void evtCardEffectDestroyTask(KwlnTask* task)
{
  s32 i;
  RwTexture** texture;
  u16* resId;
  EvtMessageWork* work;

  work = task->workData;
  for (i = 0; i < work->loadCount; i++) {
    texture = &work->textures[i];
    if (*texture != NULL) {
      RwTextureDestroy(*texture);
    }
  }
  for (i = 0; i < 7; i++) {
    resId = &work->resIds[i];
    if (*resId != 0) {
      MT_Scene_DestroyRes(*resId);
    }
  }
  if (work->handle10 != NULL) {
    H_Cdvd_Destroy(work->handle10);
    work->handle10 = NULL;
  }
  if (work->textureFileRequests[0] != NULL) {
    if (work->textureRequests[0] != NULL) {
      h_campPersonaCreateDispCtlFreeTask(work->textureRequests[0],work->textureFileRequests[0]);
    }
    H_Cdvd_Destroy(work->textureFileRequests[0]);
    work->textureFileRequests[0] = NULL;
  }
  if (work->textureFileRequests[1] != NULL) {
    if (work->textureRequests[1] != NULL) {
      h_campPersonaCreateDispCtlFreeTask(work->textureRequests[1],work->textureFileRequests[1]);
    }
    H_Cdvd_Destroy(work->textureFileRequests[1]);
    work->textureFileRequests[1] = NULL;
  }
  evtMessageWindowClose(&work->windowA);
  evtMessageWindowClose(&work->windowB);
  if (work->resStates != 0) {
    RwFree(work->resStates);
  }
  RwFree(work);
  return;
}
// FUN_003A2090
KwlnTask* evtCardEffectCreateTask(KwlnTask* parent, s32 eventNo, s32 kind, u16 actorId)
{
  EvtMessageWork* work;

  work = (EvtMessageWork *)RwMalloc(0xfc, 0x40000);
  memset(work,0,0xfc);
  work->socialLinkId = eventNo;
  work->kind = kind;
  work->actorId = actorId;
  return kwlnTaskCreate(parent, "Card Effect", KWLN_PRIO_EVENT_VIEWER_PLUS_1,
                        evtCardEffectUpdateTask, evtCardEffectDestroyTask, work);
}
