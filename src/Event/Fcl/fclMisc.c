




u32 itfMesMngGetFlags(s32 handle);



















/* FUSION_GLOBALS */



// Same body as fclMiscMarkSlotForRelease. Retail inlines it into fclMiscUpdateRequest and calls fclMiscMarkSlotForRelease out of line from fclMiscUpdateMsgAssistTask.
static inline void FclMiscMarkSlotForRelease(FclAssistManager* work, s32 index)
{
  FclAssistSlot* slot;

  if (work == 0) {
    K_Assert("fclMisc.c", 0x3eb);
  }
  if (index < 0 || index > 0xb) {
    K_Assert("fclMisc.c", 0x3ec);
  }
  slot = &work->slots[index];
  slot->flags |= FCL_ASSIST_SLOT_RELEASE_PENDING;
}

// Whether the sprite set of a slot is loaded. Retail inlines it into fclMiscUpdateRequest.
static inline u32 FclMiscSlotLoaded(FclAssistManager* work, s32 index)
{
  FclAssistSlot* slot;

  if (work == 0) {
    K_Assert("fclMisc.c", 0x3e3);
  }
  slot = &work->slots[index];
  return slot->flags & FCL_ASSIST_SLOT_LOADED;
}

// Constructor of a handle: retail inlines it wherever a handle is set up
static inline void FclMiscHandleReset(NmMesWindow* h)
{
  if (h != 0) {
    h->handle = -1;
    h->openState = 0;
    h->paused = 0;
    h->pendingChoiceRecord = -1;
    h->defaultChoice = 1;
    h->choice = 1;
  }
}

/* FUSION_EXACT_PROTOS */










typedef struct FclMisc9850Work
{
    s32 facility;
    s32 active;
    u8 pad_08[4];
    s16 fadeInFrames;
    s16 fadeOutFrames;
    u8 pad_10[8];
    s32 status;
    u8 pad_1c[0xa8];
    KwlnTask* drawHandle;
    u8 pad_c8[4];
    u32 battlePackage;
    u8 pad_d0[0xc];
    u32 initialData[3];
    u8 pad_e8[4];
} FclMisc9850Work;
void h_campStatusDrawPersonaCard(CampVec2 position, f32 depth, const CampStatPreview *preview,
                  DatPersonaWork *persona, s32 fade);
void h_campStatusDrawPersonaCardNoValues(CampVec2 position, f32 depth, CampStatPreview* unused,
                  DatPersonaWork *persona, s32 fade);
void h_campStatusDrawPersonaCardTotalStats(CampVec2 position, f32 alpha, const CampStatPreview *preview,
                  DatPersonaWork *persona, s32 fade);
void h_campPersonaDispCtlDraw(KwlnTask *task);
extern f32 sinf(f32 angle);
extern s8 datGetSocialLinkLevel(s16 socialLink);
static char sFclStatusRankFormat[4] = "%d";
static char sFclStatusBonusFormat[4] = "%6d";
void H_Chrdsp_SetPosition(s16 index, RwV2d position);
void H_Chrdsp_SetAlpha(s16 index, u8 alpha);
void H_Chrdsp_StartDraw(s16 index, s16 value);


#define CONCAT13(a,b) ((((u32)(a) & 0xffu) << 24) | ((u32)(b) & 0x00ffffffu))

void h_campPersonaDispCtlSetAlpha(KwlnTask *task, u32 mode);
u32 h_campPersonaDispCtlGetTint(KwlnTask *task);
void h_campPersonaDispCtlSetPersona(KwlnTask *task, u32 personaId, u32 tint);

#include "Event/Fcl/fclTrace.h"
#include "hsndIds.h"

#ifndef CONCAT44
#define CONCAT44(hi,lo) ((((u64)(hi)) << 32) | (u32)(lo))
#endif
extern void H_Chrdsp_RequestBust(s16 index, s16 characterId, s16 bustFileGroup, s16 variant);
extern void H_Chrdsp_SetDrawMiddleLayer(s16 slot, u32 enable);
extern void H_Chrdsp_SetDrawTopLayer(s16 slot, u32 enable);
extern char sBankNoFmt[]; /* BankNo:%d\n */

extern RtQuat sPsModelLightRotationInitializer;
/* Yaw axis (0, 1, 0) passed with record.angle to rotate the Persona model matrix before translation and camera composition: static float data, not assist text, and distinct from the
 * lighting quaternion sPsModelLightRotationInitializer. */
static const RwV3d sPsModelYawAxis = { 0.0f, 1.0f, 0.0f }; // 006a4250
static const RwV3d sFclMiscUnitScale = { 1.0f, 1.0f, 1.0f }; // 006a4260
/* Two assist handles of the facility menu (the second is the one fclMiscShowMessage drives). */
extern KwlnTask* h_campPersonaCreateDispCtlDrawTask(KwlnTask* parent, u32 priority, f32 depth, u32 personaId, u32 tint);

extern FclAssistManager* gFclAssistManager;

/* Region 0x390000-0x3CFFFF recovered prototypes */





extern void datPsModelGetAmbientColor(u32 group, u32 personaId, RwRGBAReal* outColor);
extern void datPsModelGetDirectionalColor(u32 group, u32 personaId, RwRGBAReal* outColor);

extern s32 itfMesMngGetRowState(s32 windowIndex); /* lint: allow H011 -- fclMiscUpdateHandle's "< 0" test uses the full s32 return register. */



/* Region call-cast macros */




// Retail inlines the early-return pending-slot lookup.
static inline FclAssistSlot* FclMiscFindPendingSlot(NmNode* node, s32 index)
{
    for (; node != NULL; node = node->next) {
        FclAssistSlot* slot = node->obj;
        if (slot->index == index) {
            return slot;
        }
    }
    return NULL;
}
/* Queue the sprite set of message-window slot `slotIndex` (0..0xa) for loading, or cancel its pending release.
 * The manager has 11 slots; the assertions also admit 0xb, which is out of bounds.
 * slot=&work->slots[slotIndex]; the release bit it clears is the one fclMiscMarkSlotForRelease sets. */
// FUN_003C8400
u32 fclMiscRequestSlotLoad(FclAssistManager* work, s32 slotIndex)
{
    FclAssistSlot* slot;

    if (work == NULL) {
        K_Assert("fclMisc.c", 0x396);
    }
    if (slotIndex < 0 || slotIndex > 0xb) {
        K_Assert("fclMisc.c", 0x397);
    }
    slot = &work->slots[slotIndex];
    if ((slot->flags & FCL_ASSIST_SLOT_LOADED) == 0) {
        if (FclMiscFindPendingSlot(work->pending->list.head, slotIndex) == NULL) {
            NmNode* node;

            slot->index = slotIndex;
            node = nmListAppendNewNode(work->pending, work->pending->list.count + 1, 0);
            if (node == NULL) {
                K_Assert("nmlist.h", 0x50);
            }
            node->obj = slot;
            return 1;
        }
    }
    if ((slot->flags & FCL_ASSIST_SLOT_RELEASE_PENDING) != 0) {
        slot->flags &= ~4;
    }
    return 0;
}
/* Start or poll only the head of the message sprite queue, marking and dequeuing it when ready. Then process
 * releases for slots 0-10, deferring any still loading. Always return 0. Slot 0 loads facility/i_jmes01.spr,
 * others facility/i_jmes_b%02d.spr. When datGetScenarioMode is nonzero, slot 1 uses i_jmes_b03.spr and slot 9
 * uses AGS_i_jmes_b%02d.spr. Slot 6 therefore uses i_jmes_b06.spr in both modes. */
// FUN_003C8550
u32 fclMiscUpdateSlotLoads(FclAssistManager* work)
{
  char name[32];
  s32 i;
  u32 loaded;
  u32 resource;
  FclAssistSlot* slot;
  FclAssistSlot* pending;
  NmNode* node;

  if (work == 0) {
    K_Assert("fclMisc.c",0x3ad);
  }
  node = work->pending->list.head;
  if (node != 0) {
    pending = node->obj;
    if (pending->sprite == 0) {
      if (pending->index == 0) {
        sprintf(name,"facility/i_jmes01.spr");
      } else {
        loaded = datGetScenarioMode();
        if (loaded != 0) {
        if (pending->index == 1) {
          sprintf(name,"facility/i_jmes_b03.spr",pending->index);
        } else if (pending->index == 9) {
          sprintf(name,"facility/AGS_i_jmes_b%02d.spr",pending->index);
        } else {
          sprintf(name,"facility/i_jmes_b%02d.spr",pending->index);
        }
        } else {
          sprintf(name,"facility/i_jmes_b%02d.spr",pending->index);
        }
      }
      pending->sprite = campD8LoadSpritePack(name);
    } else {
      loaded = campD8IsSpritePackLoaded((s16 *)pending->sprite);
      if (loaded != 0) {
        pending->flags = pending->flags | FCL_ASSIST_SLOT_LOADED;
        nmListRemoveAndFreeNode(work->pending,&work->pending->list,node);
      }
    }
  }
  slot = work->slots;
  for (i = 0; i < 0xb; i++) {
    resource = slot->flags;
    if ((resource & 4) != 0) {
      if (slot->sprite != 0) {
        loaded = campD8IsSpritePackLoaded((s16 *)slot->sprite);
        if (loaded != 0) {
          slot->flags &= ~(u32)FCL_ASSIST_SLOT_RELEASE_PENDING;
          slot->flags &= ~(u32)FCL_ASSIST_SLOT_LOADED;
          campD8FreeSpritePack(slot->sprite);
          slot->sprite = NULL;
        }
      } else {
        slot->flags &= ~(u32)FCL_ASSIST_SLOT_RELEASE_PENDING;
        slot->flags &= ~(u32)FCL_ASSIST_SLOT_LOADED;
      }
    }
    slot++;
  }
  return 0;
}
// FUN_003C8770


u32 fclMiscMarkSlotForRelease(FclAssistManager* work, s32 slotIndex)
{
  FclAssistSlot* slot;

  K_ASSERT(work != 0, 0x3eb);
  K_ASSERT(slotIndex >= 0 && slotIndex <= 0xb, 0x3ec);
  slot = &work->slots[slotIndex];
  slot->flags |= FCL_ASSIST_SLOT_RELEASE_PENDING;
  return 0;
}
 
 
// FUN_003C8810
u32 fclMiscPruneLists(FclAssistManager* manager)
{
  NmNode* item;

  item = manager->pending->list.head;
  while (item != NULL) {
    if (((FclAssistSlot*)item->obj)->sprite == 0) {
      item = nmListRemoveAndFreeNode(manager->pending, &manager->pending->list, item);
    }
    else {
      item = item->next;
    }
  }
  item = manager->entries->list.head;
  while (item != NULL) {
    if ((((FclMiscRequest*)item->obj)->flags & FCL_ASSIST_REQUEST_ACTIVE) == 0) {
      item = nmListRemoveAndFreeNode(manager->entries, &manager->entries->list, item);
    }
    else {
      item = item->next;
    }
  }
  return 0;
}

// FUN_003C88D0


void fclMiscCreateMsgAssistTask(void)
{
  NmContext* list;
  FclAssistManager* work;
  NmMesWindow* handle;

  handle = &gFclMiscHandles[0];
  list = nmListAllocContext(0xa0, 0, 0, 0);
  work = list->work;
  work->entries = list;
  list = nmListAllocContext(0xc, 0, 0, 0);
  work->pending = list;
  work->flags |= FCL_ASSIST_DISPATCH_PENDING;
  gFclAssistManager = work;
  FclMiscHandleReset(handle);
  /* MsgAssist uses the global manager, not the incoming task. A hold or error can skip this draw-band task. */
  kwlnTaskCreate(0, "MsgAssist", KWLN_PRIO_ETC_DRAW, fclMiscUpdateMsgAssistTask, 0, 0);
}




/* Per-frame update of the message assist manager (queued message windows and their sprite sets). */
// FUN_003C89A0
void* fclMiscUpdateMsgAssistTask(KwlnTask* task)
{
    FclAssistManager* work;
    NmNode* node;
    FclMiscRequest* request;
    u32 result;
    s32 i;

    work = gFclAssistManager;
    if ((work->flags & (u32)FCL_ASSIST_DISPATCH_PENDING) != 0) {
        if ((work->flags & (u32)FCL_ASSIST_DRAIN) != 0) {
            fclMiscPruneLists(gFclAssistManager);
            result = fclMiscPendingIsEmpty();
            if (result != 0) {
                work->flags &= ~2;
                fclMiscSetStateFlags(0);
                nmListClear(work->entries, &work->entries->list);
                for (i = 0; i < 0xb; i++) {
                    fclMiscMarkSlotForRelease(work, i);
                }
            }
        } else {
            node = work->entries->list.head;
            request = node == 0 ? 0 : node->obj;
            if (request != 0) {
                work->flags &= ~1;
                fclMiscCreateAssistWindow(&request->handle, request->bmd);
                fclMiscRequestSlotLoad(work, 0);
                fclMiscRequestSlotLoad(work, request->slotIndex);
                request->flags |= FCL_ASSIST_REQUEST_ACTIVE;
                request->flags |= FCL_ASSIST_REQUEST_WAIT_SLOTS;
            }
        }
    }
    node = work->entries->list.head;
    if (node != 0) {
        request = node->obj;
        if ((request->flags & (u32)FCL_ASSIST_REQUEST_ACTIVE) != 0 && fclMiscUpdateRequest(work, request) != 0) {
            work->flags |= FCL_ASSIST_DISPATCH_PENDING;
            nmListRemoveAndFreeNode(work->entries, &work->entries->list, node);
        }
    }
    fclMiscUpdateSlotLoads(work);
    return KWLNTASK_CONTINUE;
}
/* measured: 003c8b50 nd 8 -> 0 with opt_propagation off */
#pragma push
#pragma opt_propagation off
/* Advance one queued message request; returns 1 when it has finished and can be dropped.
 * State machine of one queued request: flag 4 (closing) -> when the message handle is done (itfMesMngGetFlags &
 * 0x3300 == 0) release the handle and the slots and return 1. */
// FUN_003C8B50
u32 fclMiscUpdateRequest(FclAssistManager* work, FclMiscRequest* request)
{
    s32 slot;

    if ((request->flags & FCL_ASSIST_REQUEST_CLOSING) != 0) {
        if ((itfMesMngGetFlags(request->handle.handle) & (ITF_MES_LABEL_PHASE_MASK | ITF_MES_FRAME_PHASE_MASK)) == 0) {
            fclMiscReleaseHandle(&request->handle);
            if ((work->stateFlags & 1) == 0) {
                FclMiscMarkSlotForRelease(work, 0);
            }
            slot = request->slotIndex;
            if ((work->stateFlags & (1 << slot)) == 0) {
                FclMiscMarkSlotForRelease(work, slot);
            }
            return 1;
        }
        return 0;
    }
    if ((request->flags & FCL_ASSIST_REQUEST_WAIT_SLOTS) != 0) {
        if (FclMiscSlotLoaded(work, 0) == 0) {
            return 0;
        }
        slot = request->slotIndex;
        if (FclMiscSlotLoaded(work, slot) == 0) {
            return 0;
        }
        request->flags &= ~1;
        {
            NmMesWindow* handle = &request->handle;
            fclMiscOpenAssistRequestMessage(handle, request->slotIndex, request->messageIndex);
        }
    }
    fclMiscUpdateHandle(&request->handle);
    if (fclMiscHandleState(&request->handle) == 0) {
        fclMiscCloseHandle(&request->handle);
        request->flags |= FCL_ASSIST_REQUEST_CLOSING;
    }
    return 0;
}
#pragma pop
#pragma opt_propagation reset
// FUN_003C8D80
s32 fclMiscPendingIsEmpty(void)
{
    return gFclAssistManager->pending->list.head == 0;
}
// FUN_003C8DA0
void fclMiscOrStateFlags(u32 flags)
{
  gFclAssistManager->stateFlags |= flags;
}
// FUN_003C8DC0
void fclMiscSetStateFlags(u32 flags)
{
    gFclAssistManager->stateFlags = flags;
}
// FUN_003C8DD0
void fclMiscSetBmdSource(BmdHeader* source)
{
  gFclAssistManager->source = source;
}
// FUN_003C8DE0


u32 fclMiscQueueRequest(s32 slotIndex, s32 messageIndex, s32 argB, u16 mode)
{
  FclAssistManager* work;
  FclMiscRequest* request;
  NmNode* node;
  BmdHeader* resource;

  work = gFclAssistManager;
  K_ASSERT(work->source != 0, 0x4ae);
  resource = work->source;
  node = nmListAppendNewNode(work->entries, work->entries->list.count + 1, 0x30);
  request = node->obj;
  request->node = node;
  request->slotIndex = slotIndex;
  request->messageIndex = messageIndex;
  request->argB = argB;
  request->bmd = resource;
  request->mode = mode;
  return 0;
}
// FUN_003C8EA0


u16 fclMiscGetRecordCount(void)



{

  return gFclAssistManager->entries->list.count;

}
// FUN_003C8EC0
u32 fclMiscHasEntry(s32 slotIndex, s32 argA)
{
  NmNode* node;

  node = gFclAssistManager->entries->list.head;
  while (node != NULL) {
    if (((FclMiscRequest*)node->obj)->slotIndex == slotIndex &&
        ((FclMiscRequest*)node->obj)->messageIndex == argA) {
      return 1;
    }
    node = node->next;
  }
  return 0;
}
// FUN_003C8F20
void fclMiscSetDoneFlag(void)
{
  gFclAssistManager->flags |= FCL_ASSIST_DRAIN;
}
// FUN_003C8F40


void fclMiscPruneAssistLists(void)



{
  fclMiscPruneLists(gFclAssistManager);


  return;

}

// FUN_003C8F70


void fclMiscCancelActiveMessage(void)



{

  H_Snd_StopChannelNow(HSND_CHANNEL_VOICE,0);
  fclMiscCloseActiveHandle();


  return;

}
// FUN_003C8FA0
void fclMiscCloseActiveHandle(void)
{
  FclMiscRequest* request;

  if (gFclAssistManager->entries->list.head != NULL) {
    request = gFclAssistManager->entries->list.head->obj;
    if ((request->flags & FCL_ASSIST_REQUEST_ACTIVE) != 0) {
      fclMiscCloseHandle(&request->handle);
      request->flags |= FCL_ASSIST_REQUEST_CLOSING;
    }
  }
}
// FUN_003C9000
void fclMiscDrawSlotSprite(int x, int y, f32 depth, u8 alpha, int slot, u32 frame, f32 scaleX, f32 scaleY)
{
  FclAssistManager* work;
  MaestroRenderNode* sprite;

  work = (FclAssistManager*)gFclAssistManager;
  if ((work->slots[slot].flags & FCL_ASSIST_SLOT_LOADED) != 0) {
    sprite = campD8MakeSprite(NULL, work->slots[slot].sprite, frame);
    sprite->x = (float)x;
    sprite->y = (float)y;
    sprite->depth = depth;
    sprite->alphaLoss = 0xff - alpha;
    sprite->xScale = (u16)(4096.0f * scaleX);
    sprite->yScale = (u16)(4096.0f * scaleY);
    campD8DrawSpriteNode(sprite, 1);
    campD8FreeSpriteNode(sprite);
  }
}
// FUN_003C91B0


u8 fclMiscCreateAssistWindow(NmMesWindow* handle, BmdHeader* resource)
{
  s32 id;

  FclMiscHandleReset(handle);
  if (handle->handle < 0) {
    id = itfMesMngInitialize(resource);
    handle->handle = id;
    itfMesMngApplyWindowPreset(id, ITF_MES_WINDOW_ASSIST);
    return 1;
  }
  return 0;
}
// FUN_003C9240
void fclMiscReleaseHandle(NmMesWindow *window)
{
    fclMiscCloseHandle(window);

    if (window->handle >= 0) {
        itfMesMngDestroyHandle(window->handle);
        window->handle = -1;
        window->openState = 0;
        window->paused = 0;
    }
}
/* Open record messageIndex of the request's BMD on this handle's window and route it to assistSlot. An
 * invalid handle does nothing. */
// FUN_003C9290


u32 fclMiscOpenAssistRequestMessage(NmMesWindow* handle, u32 assistSlot, u32 messageIndex)
{
  if (handle->handle < 0) {
    return 0;
  }
  itfMesMngSetFlagBits(handle->handle, ITF_MES_OPEN_WITH_MESSAGE);
  itfMesMngRequestMessage(handle->handle, messageIndex, 0);
  itfMesMngStyleRowText(handle->handle, 1, 5, 0x20, 0);
  itfMesMngSetAssistSlot(handle->handle, assistSlot);
  handle->openState = 1;
  return 0;
}

// FUN_003C9340
s32 fclMiscHandleState(NmMesWindow *window)
{
    s32 result;

    if (window->handle < 0) {
        result = 0;
    }
    else if ((window->paused != 0) && (window->openState == NMMESWIN_PRINTED)) {
        result = 0;
    }
    else {
        result = window->openState;
    }
    return result;
}
/* Per-frame state step of one message window handle.
 * OpenState 1 waits for the window's row state to turn negative (opened), 2 clears a pending choice and waits until
 * the handle is not paused, 3 closes the handle. */
// FUN_003C9390
void fclMiscUpdateHandle(NmMesWindow* handle)
{
  s32 state;

  state = handle->handle;
  if (state < 0) {
    return;
  }
  switch (handle->openState) {
  case 0:
    return;
  case NMMESWIN_PRINTING:
    if (itfMesMngGetRowState(state) < 0) {
      handle->openState = 2;
    }
    break;
  case NMMESWIN_PRINTED:
    if (handle->pendingChoiceRecord >= 0) {
      handle->pendingChoiceRecord = -1;
    }
    if (handle->paused == 0) {
      handle->openState = 3;
    }
    break;
  case NMMESWIN_CLOSING:
    fclMiscCloseHandle(handle);
    break;
  }
}
// FUN_003C9460
u32 fclMiscCloseHandle(NmMesWindow *window)
{
    u32 result;

    if (window == 0) {
        result = 0;
    }
    else if ((s32)window->handle < 0) {
        result = 0;
    }
    else {
        itfMesMngSetRowState(window->handle, 0);
        itfMesMngCloseWindow(window->handle);
        itfMesMngReleaseRowText(window->handle, 0);
        window->openState = 0;
        result = 1;
    }
    return result;
}
// FUN_003C94E0
u32 fclMiscCreatePopupWindow(BmdHeader* bmd)
{
  NmMesWindow* handle;
  s32 id;

  handle = &gFclMiscHandles[1];
  FclMiscHandleReset(handle);
  if (handle->handle < 0) {
    id = itfMesMngInitialize(bmd);
    handle->handle = id;
    itfMesMngApplyWindowPreset(id, ITF_MES_WINDOW_POPUP);
    return 1;
  }
  return 0;
}
/* Position and size a message window from the tag table's layout arguments.
 * Reads the four frTagTable arguments (x, y, width, lines): -1 for x or y centres the window on the 640x448 screen
 * (0x140 - w/2, 0xe0 - h/2), width -1 selects a preset size table {400,4},{200,2},{500,6}. */
// FUN_003C9570
void fclMiscApplyMessageLayout(s32 window)
{
  int x;
  int width;
  int height;
  int special = 0;
  int index = 0;
  int y;
  int sizeTable[6] = {400, 4, 200, 2, 500, 6};
  int specialHeights[3] = {128, 78, 178};

  if ((short)(width = frTagTableGetArgument2()) == -1) {
    special = 1;
    index = frTagTableGetArgument3();
    width = sizeTable[index * 2];
    height = sizeTable[index * 2 + 1] * 25;
  }
  else {
    height = frTagTableGetArgument3() * 25;
  }

  if ((short)(x = frTagTableGetArgument0()) == -1) {
    x = 0x140 - (width >> 1);
  }

  y = frTagTableGetArgument1();
  if ((short)y == -1) {
    y = 0xe0 - (height >> 1);
  }

  if (special) {
    itfMesMngSetRowPosition(window,0x4d0,0x4e0);
    itfMesMngSetFramePosition(window,0,0x408,0,0x2800,specialHeights[index] << 3);
    itfMesMngSetMarkerPosition(window,0x254,specialHeights[index] + 0x71);
  }
  else {
    itfMesMngSetRowPosition(window,x << 4,y << 3);
    itfMesMngSetFramePosition(window,x << 4,y << 3,0,width << 4,height << 3);
  }
}
// FUN_003C9790


u8 fclMiscShowMessage(u32 recordIndex)
{
  NmMesWindow* handle = &gFclMiscHandles[1];

  if (handle->handle < 0) {
    return 0;
  }
  itfMesMngSetFlagBits(handle->handle, ITF_MES_OPEN_WITH_MESSAGE);
  itfMesMngRequestMessage(handle->handle, recordIndex, 0);
  fclMiscApplyMessageLayout(handle->handle);
  itfMesMngStyleRowText(handle->handle, 0, 0, 0x20, 0);
  handle->openState = 1;
  itfMesMngSetChoiceState(handle->handle, -1);
  return 1;
}

// FUN_003C9840
int psStatusUpdateNop(void)
{
  return 0;
}

/* Facility: 0 battle, 1 shuffle, 2 combine, 3 antique, 4 book. */
/* For facility 0-4, return a Persona status task with low, high and Persona draw children.
 * Store the fade times as signed frame counts, clamping each to at least one frame. */
// FUN_003C9850
KwlnTask *psStatusStart(KwlnTask *parent, s32 facility, u16 fadeInFrames, u16 fadeOutFrames)
{
  K_ASSERT(facility >= 0 && facility < 5, 0x661);
  {
    const char* packages[5] = { "facility/pss_battle.pak", "facility/pss_shuffle.pak", "facility/pss_combine.pak",
                                "facility/pss_antique.pak", "facility/pss_book.pak" };
    code callbacks[5][3] = { { (code)psStatusUpdateNop, (code)psStatusDrawLowBattle, (code)psStatusDrawHighBattle },
                             { (code)psStatusUpdateNop, (code)psStatusDrawLowShuffle, (code)psStatusDrawHighShuffle },
                             { (code)psStatusUpdateNop, (code)psStatusDrawLowCombine, (code)psStatusDrawHighCombine },
                             { (code)psStatusUpdateNop, (code)psStatusDrawLowAntique, (code)psStatusDrawHighAntique },
                             { (code)psStatusUpdateNop, (code)psStatusDrawLowBook, (code)psStatusDrawHighBook } };
    FclMisc9850Work* work;
    KwlnTask* task;

    work = (FclMisc9850Work*)RwMalloc(0xec, 0x40000);
    memset(work, 0, 0xec);
    work->active = 1;
    work->facility = facility;
    work->battlePackage = (u32)packages[facility];
    memcpy(work->initialData, callbacks[facility], sizeof(callbacks[0]));
    work->fadeInFrames = fadeInFrames;
    work->fadeOutFrames = fadeOutFrames;
    if (work->fadeInFrames < 1) {
      work->fadeInFrames = 1;
    }
    if (work->fadeOutFrames < 1) {
      work->fadeOutFrames = 1;
    }
    work->status = -1;
    task = kwlnTaskCreate(parent, "psStatus", KWLN_PRIO_GAME_ROOT_BASE, psStatusUpdateTask, psStatusDestroyTask, work);
    kwlnTaskCreate(task, "psStatusDrawLow", KWLN_PRIO_2D_DRAW_BEGIN_PLUS_12, psStatusUpdateDrawLowTask, 0, work);
    kwlnTaskCreate(task, "psStatusDrawHigh", KWLN_PRIO_ETC_DRAW_MINUS_21, psStatusUpdateDrawHighTask, 0, work);
    work->drawHandle = h_campPersonaCreateDispCtlDrawTask(task, KWLN_PRIO_2D_DRAW_PRE_END_PLUS_25, 0.0f, 0, -1);
    printf((char*)&gTraceLineFormat, gFclMiscSourceFile, 0x67c);
    printf("psStatusStart\n");
    H_Dbprt_FmtLog("psStatusStart\n");
    return task;
  }
}
// FUN_003c9ab0
u32 psStatusIsLoaded(KwlnTask* task)
{
    FclMiscScreenWork* work;

    work = kwlnTaskGetWorkData(task);
    K_ASSERT(work != NULL, 0x683);
    return work->flags & PS_STATUS_LOADED;
}

// FUN_003c9b00
void psStatusSetPreview(KwlnTask* task, DatPersonaWork* persona, FclCombineResult* preview)
{
    FclMiscScreenWork* work;

    work = kwlnTaskGetWorkData(task);
    if (preview != NULL) {
        memcpy(&work->preview, preview, 0x54);
    } else {
        memset(&work->preview, 0, 0x54);
    }
    if (persona != NULL) {
        memcpy(&work->preview.persona, persona, 0x34);
    }
}

// FUN_003c9ba0
void psStatusSetPreviewPersona(KwlnTask* task, void* persona)
{
    FclMiscScreenWork* work;

    work = kwlnTaskGetWorkData(task);
    K_ASSERT(persona != NULL, 0x697);
    memcpy(&work->preview.persona, persona, 0x34);
}

// FUN_003c9c10
u32 psStatusSetComparePersonas(KwlnTask* task, const DatPersonaWork* current, const DatPersonaWork* alternate)
{
    FclMiscScreenWork* work;

    work = kwlnTaskGetWorkData(task);
    K_ASSERT(current != NULL && alternate != NULL, 0x69e);
    memcpy(&work->preview.persona, current, 0x34);
    memcpy(&work->alternatePreview.persona, alternate, 0x34);
    if ((work->flags & PS_STATUS_SLIDING) == 0) {
        work->slideFrame = (s16)(work->index * work->slideFrames);
    }
    work->flags |= PS_STATUS_SLIDING;
    return 1;
}
// FUN_003C9CD0
void psStatusSetPersonaTint(KwlnTask* task, u32 tint)
{
  FclMiscScreenWork* work;

  work = kwlnTaskGetWorkData(task);
  work->personaTint = tint;
}
// FUN_003C9D00
void psStatusSetStateON(KwlnTask* task, u32 flags)
{
    FclMiscScreenWork* work;
    char *message;
    char *source;

    work = kwlnTaskGetWorkData(task);
    work->flags |= flags;
    message = (char *)&gTraceLineFormat;
    source = gFclMiscSourceFile;
    printf(message, source, 0x6b3);
    printf("psStatusSetStateON %d\n", flags);
    H_Dbprt_FmtLog("psStatusSetStateON %d\n", flags);
}
// FUN_003C9D80
void psStatusSetStateOFF(KwlnTask* task, u32 flags)
{
    FclMiscScreenWork* work;
    char *message;
    char *source;

    work = kwlnTaskGetWorkData(task);
    work->flags &= ~flags;
    message = (char *)&gTraceLineFormat;
    source = gFclMiscSourceFile;
    printf(message, source, 0x6b9);
    printf("psStatusSetStateOFF %d\n", flags);
    H_Dbprt_FmtLog("psStatusSetStateOFF %d\n", flags);
}
// FUN_003C9E00
void psStatusSetLabelMode(KwlnTask* task, u16 labelMode)
{
    FclMiscScreenWork* work;

    work = kwlnTaskGetWorkData(task);
    work->labelMode = labelMode;
}
// FUN_003C9E30
void psStatusSetTabs(KwlnTask* task, s8 count, s8 index)
{
    FclMiscScreenWork* work;

    work = kwlnTaskGetWorkData(task);
    work->count = count;
    work->index = index;
}
// FUN_003C9E70
void psStatusSetTabIndex(KwlnTask* task, s8 value)
{
    s32 limit;
    s32 v;
    FclMiscScreenWork* work;

    work = kwlnTaskGetWorkData(task);
    work->index = value;
    v = value;
    if (v < 0) {
        work->index = 0;
    } else {
        limit = work->count;
        v = v < limit;
        if (v != 0) {
            return;
        }
        work->index = limit - 1;
    }
}
// FUN_003C9EE0
s8 psStatusGetTabIndex(KwlnTask* task)
{
    FclMiscScreenWork* work;

    work = kwlnTaskGetWorkData(task);
    return work->index;
}
// FUN_003C9F10
void psStatusSetFadeInFrames(KwlnTask* task, s16 frames)
{
    FclMiscScreenWork* work;

    work = kwlnTaskGetWorkData(task);
    work->fadeInFrames = frames;
    if (frames == 0) {
        work->fadeInFrames = 1;
    }
}
// FUN_003C9F60
void psStatusSetFadeOutFrames(KwlnTask* task, s16 frames)
{
    FclMiscScreenWork* work;

    work = kwlnTaskGetWorkData(task);
    work->fadeOutFrames = frames;
    if (frames == 0) {
        work->fadeOutFrames = 1;
    }
}
/* Stores the literal 15 as the slide duration (SLUS 3c9fc0-c4) although fclShop.c passes 8, 8: both extra arguments are ignored and kept for the ABI. */
// FUN_003C9FB0
void psStatusSetSlideTo15Frames(KwlnTask* task, s32 unusedA, s32 unusedB)
{
    FclMiscScreenWork* work;

    work = kwlnTaskGetWorkData(task);
    work->slideFrames = 0xf;
}
/* Loads the sprite sets of the psStatus package.
 * Clears the camp resources, registers archive files 0..2 as camp resources 6, 8 and 10, file 3 as spriteA and file 4
 * as spriteB (battle, shuffle, antique) or spriteC (combine, book). */
// FUN_003C9FE0
void psStatusSpriteInit(FclMiscScreenWork* work)
{
  HCdvd* archive;
  void* data;
  MaestroBlobNode* spriteSet;
  u32 size;

  archive = work->archive;
  printf((char*)&gTraceLineFormat, gFclMiscSourceFile, 0x718);
  printf("psStatusSpriteInit 0\n");
  H_Dbprt_FmtLog("psStatusSpriteInit 0\n");
  h_perefect2ClearCampResources();
  printf((char*)&gTraceLineFormat, gFclMiscSourceFile, 0x71a);
  printf("psStatusSpriteInit 1\n");
  H_Dbprt_FmtLog("psStatusSpriteInit 1\n");
  data = H_Cdvd_ArchiveGetFile(archive, PSS_PAK_MAIN03, &size);
  data = campD8LoadSpritePackFromMemory(data);
  h_perefect2SetCampResource(CAMP_RES_MAIN03, data);
  data = H_Cdvd_ArchiveGetFile(archive, PSS_PAK_MAIN05, &size);
  data = campD8LoadSpritePackFromMemory(data);
  h_perefect2SetCampResource(CAMP_RES_MAIN05, data);
  data = H_Cdvd_ArchiveGetFile(archive, PSS_PAK_STATUS02, &size);
  data = campD8LoadSpritePackFromMemory(data);
  h_perefect2SetCampResource(CAMP_RES_STATUS02, data);
  data = H_Cdvd_ArchiveGetFile(archive, PSS_PAK_ALL_STATUS, &size);
  spriteSet = campD8LoadSpritePackFromMemory(data);
  work->spriteA = spriteSet;
  switch (work->facility) {
  case 0:
  case 1:
    data = H_Cdvd_ArchiveGetFile(archive, PSS_PAK_EXTRA_SHEET, &size);
    spriteSet = campD8LoadSpritePackFromMemory(data);
    work->spriteB = spriteSet;
    break;
  case PS_STATUS_FACILITY_ANTIQUE:
    data = H_Cdvd_ArchiveGetFile(archive, PSS_PAK_EXTRA_SHEET, &size);
    spriteSet = campD8LoadSpritePackFromMemory(data);
    work->spriteB = spriteSet;
    break;
  case PS_STATUS_FACILITY_COMBINE:
  case PS_STATUS_FACILITY_BOOK:
    data = H_Cdvd_ArchiveGetFile(archive, PSS_PAK_EXTRA_SHEET, &size);
    spriteSet = campD8LoadSpritePackFromMemory(data);
    work->spriteC = spriteSet;
    break;
  }
  printf((char*)&gTraceLineFormat, gFclMiscSourceFile, 0x730);
  printf("psStatusSpriteInit 2\n");
  H_Dbprt_FmtLog("psStatusSpriteInit 2\n");
}
/* measured: 003CA230 nd 8 -> 0; retain the argument order of the typed archive logs. */
#pragma push
#pragma opt_propagation off
// FUN_003CA230
void* psStatusUpdateTask(KwlnTask *task)
{
    FclMiscScreenWork *work = kwlnTaskGetWorkData(task);

    switch (work->state) {
    case 1:
        work->state = 2;
        printf((char *)&gTraceLineFormat, gFclMiscSourceFile, 0x73d);
        printf("psStatusCalc START\n");
        H_Dbprt_FmtLog("psStatusCalc START\n");
        /* fall through */
    case PS_STATUS_STATE_LOAD:
        work->state = 3;
        work->archive = H_Cdvd_Request(work->package, 1);
        printf((char *)&gTraceLineFormat, gFclMiscSourceFile, 0x741);
        {
            const char *format = "psStatusCalc LOAD %s %x\n";
            const char *path = work->package;
            u32 archiveAddress = (u32)work->archive;
            printf(format, path, archiveAddress);
        }
        {
            const char *format = "psStatusCalc LOAD %s %x\n";
            const char *path = work->package;
            u32 archiveAddress = (u32)work->archive;
            H_Dbprt_FmtLog(format, path, archiveAddress);
        }
        /* fall through */
    case PS_STATUS_STATE_WAIT_LOAD:
        if (H_Cdvd_IsFileLoaded(work->archive) != 0) {
            psStatusSpriteInit(work);
            work->state = 4;
            work->flags |= PS_STATUS_LOADED;
            printf((char *)&gTraceLineFormat, gFclMiscSourceFile, 0x747);
            printf("psStatusCalc LOAD_SYNC\n");
            H_Dbprt_FmtLog("psStatusCalc LOAD_SYNC\n");
        }
        break;
    case PS_STATUS_STATE_UPDATE:
        if ((work->flags & PS_STATUS_FADE_IN) != 0) {
            work->flags |= PS_STATUS_VISIBLE;
            work->fadeFrame++;
            work->drawAlpha = work->fadeFrame * 255 / work->fadeInFrames;
            if (work->fadeFrame >= work->fadeInFrames) {
                work->fadeFrame = 0;
                work->flags &= ~8;
            }
        } else if ((work->flags & PS_STATUS_FADE_OUT) != 0) {
            work->fadeFrame++;
            work->drawAlpha = 255 - work->fadeFrame * 255 / work->fadeOutFrames;
            if (work->fadeFrame >= work->fadeOutFrames) {
                work->fadeFrame = 0;
                work->flags &= ~0x10;
                work->flags &= ~1;
            }
        }
        if ((work->flags & PS_STATUS_SLIDING) != 0) {
            if (work->index == 0) {
                work->slideFrame--;
                if (work->slideFrame <= 0) {
                    work->flags &= ~0x40;
                }
            } else if (work->index == 1) {
                work->slideFrame++;
                if (work->slideFrame >= work->slideFrames) {
                    work->flags &= ~0x40;
                }
            }
        }
        work->update(work);
        if ((work->flags & PS_STATUS_VISIBLE) != 0) {
            if ((work->flags & PS_STATUS_RESET_PERSONA) != 0) {
                h_campPersonaDispCtlSetPersona(work->drawTask, 0, (work->personaTint & ~0xff) | (u8)h_campPersonaDispCtlGetTint(work->drawTask));
                work->flags &= ~4;
            }
            h_campPersonaDispCtlSetPersona(work->drawTask, work->preview.persona.id, (work->personaTint & ~0xff) | (u8)h_campPersonaDispCtlGetTint(work->drawTask));
            h_campPersonaDispCtlSetAlpha(work->drawTask, (u8)work->drawAlpha);
        } else {
            h_campPersonaDispCtlSetPersona(work->drawTask, 0, (work->personaTint & ~0xff) | (u8)h_campPersonaDispCtlGetTint(work->drawTask));
        }
        break;
    }
    return KWLNTASK_CONTINUE;
}
#pragma opt_propagation reset
#pragma pop
// FUN_003CA610
void* psStatusUpdateDrawLowTask(KwlnTask* task)
{
    FclMiscScreenWork* work;

    work = kwlnTaskGetWorkData(task);
    if ((work->flags & PS_STATUS_VISIBLE) != 0 && work->preview.persona.id != 0) {
        work->drawLowCallback(work);
    }
    return KWLNTASK_CONTINUE;
}
// FUN_003CA660
void* psStatusUpdateDrawHighTask(KwlnTask* task)
{
    FclMiscScreenWork* work;

    work = kwlnTaskGetWorkData(task);
    if ((work->flags & PS_STATUS_VISIBLE) != 0 && work->preview.persona.id != 0) {
        work->drawHighCallback(work);
    }
    return KWLNTASK_CONTINUE;
}
// FUN_003CA6B0


void psStatusDestroyTask(KwlnTask* task)
{
  FclMiscScreenWork* work;
  void* resource;

  work = kwlnTaskGetWorkData(task);
  resource = h_perefect2GetCampResource(CAMP_RES_MAIN03);
  campD8FreeSpritePack(resource);
  resource = h_perefect2GetCampResource(CAMP_RES_MAIN05);
  campD8FreeSpritePack(resource);
  resource = h_perefect2GetCampResource(CAMP_RES_STATUS02);
  campD8FreeSpritePack(resource);
  campD8FreeSpritePack(work->spriteA);
  if (work->spriteB != 0) {
    campD8FreeSpritePack(work->spriteB);
  }
  if (work->spriteC != 0) {
    campD8FreeSpritePack(work->spriteC);
  }
  H_Cdvd_Destroy(work->archive);
  RwFree(work);
}

/* Draw one frame of a psStatus sprite set at a position with colour, pivot, rotation and scale.
 * Builds one Maestro sprite of `frame` of `spriteSet` at (x, y, depth), alpha and RGB from the color word, pivot,
 * angle, 4096*scale, and submits it (campD8MakeSprite/SetSprite/SubmitSprite). */
// FUN_003CA780
u32 psStatusDrawSprite(int x, int y, float depth, u32 color, u32 frame, s16 pivotX, u16 pivotY,
                 float angle, float scaleX, float scaleY, MaestroBlobNode* spriteSet)
{
  MaestroRenderNode* sprite;

  sprite = campD8MakeSprite(NULL, spriteSet, frame);
  sprite->x = (float)x;
  sprite->y = (float)y;
  sprite->depth = depth;
  sprite->alphaLoss = 0xff - (color & 0xff);
  sprite->red = (char)(color >> 0x18);
  sprite->green = (char)(color >> 0x10);
  sprite->blue = (char)(color >> 8);
  sprite->pivotX = pivotX;
  sprite->pivotY = pivotY;
  sprite->angle = angle;
  sprite->xScale = (u16)(4096.0f * scaleX);
  sprite->yScale = (u16)(4096.0f * scaleY);
  campD8DrawSpriteNode(sprite, 1);
  campD8FreeSpriteNode(sprite);
  return 0;
}
static inline void fclMiscClearStatusOrigin(CampVec2 *origin)
{
    u8 *bytes = (u8 *)origin;
    s32 i = sizeof(CampVec2);
    if (bytes != NULL) {
        do {
            *bytes++ = 0;
            i--;
        } while (i != 0);
    }
}

/* Draw the persona preview of the comparison panel, sliding between the two previews. */
// FUN_003CA960
void psStatusDrawComparePreview(FclMiscScreenWork *work)
{
    CampVec2 position;
    CampStatPreview *selected;
    s32 flags;

    fclMiscClearStatusOrigin(&position);
    selected = work->index == 0 ? &work->preview : &work->alternatePreview;
    flags = work->flags;
    if ((flags & 0x40) != 0) {
        s32 frame = work->slideFrame;
        s16 duration = work->slideFrames;
        f32 length = duration;
        s32 delay = (s32)(0.3f * length);
        s32 fadeFrames = (s32)(gFloat0p7 * length);
        CampStatPreview *preview;
        if (work->index == 0) {
            frame = (s16)duration - frame;
        }
        preview = work->index == 0 ? &work->alternatePreview : &work->preview;
        if (frame <= fadeFrames) {
            f32 t = (f32)frame / (f32)fadeFrames;
            f32 weight = 1.0f + sinf(4.71238899f - gHalfPi * t);
            f32 x = 80.0f * weight;
            s32 fade;
            position.x = x;
            if (work->index == 0) {
                position.x *= -1.0f;
            }
            fade = (s32)((f32)work->drawAlpha * (1.0f - weight));
            if ((work->flags & PS_STATUS_HIDE_VALUES) != 0) {
                h_campStatusDrawPersonaCardNoValues(position, 0.0f, preview, &preview->persona, fade);
            } else {
                h_campStatusDrawPersonaCard(position, 0.0f, preview, &preview->persona, fade);
            }
        }
        preview = work->index == 0 ? &work->preview : &work->alternatePreview;
        if (frame >= delay) {
            f32 t = (f32)(frame - delay) / (f32)fadeFrames;
            f32 weight = 1.0f + sinf(4.71238899f - gHalfPi * t);
            f32 x = -80.0f * (1.0f - weight);
            s32 fade;
            position.x = x;
            if (work->index == 0) {
                position.x *= -1.0f;
            }
            fade = (s32)((f32)work->drawAlpha * weight);
            if ((work->flags & PS_STATUS_HIDE_VALUES) != 0) {
                h_campStatusDrawPersonaCardNoValues(position, 0.0f, preview, &preview->persona, fade);
            } else {
                h_campStatusDrawPersonaCard(position, 0.0f, preview, &preview->persona, fade);
            }
        }
    } else {
        if ((flags & 2) != 0) {
            f32 depth = 0.0f;
            s16 fade = work->drawAlpha;
            h_campStatusDrawPersonaCardNoValues(position, depth, selected, &selected->persona, fade);
        } else {
            f32 depth = 0.0f;
            s16 fade = work->drawAlpha;
            h_campStatusDrawPersonaCard(position, depth, selected, &selected->persona, fade);
        }
    }
}
/* measured: 003CACC0 nd 88 -> 0; the tab strip element addresses hoist out of the loop. */
#pragma push
#pragma opt_loop_invariants on
/* Draw the row of tabs at the top of the psStatus screen (selected tab highlighted).
 * For count-1 tabs draws two sprites each at x = base[n] + i*step[n] (n = count - 3, tables of 5) with frames
 * 0x17/0x18 (idle/selected) and a label frame i*2+0x19/0x1a, then the last tab with 0x25/0x26. */
// FUN_003CACC0
void psStatusDrawTabStrip(FclMiscScreenWork *work)
{
    s16 base[5] = {195, 177, 159, 141, 123};
    s16 step[5] = {84, 74, 66, 60, 56};
    s32 n;
    s32 i;
    s32 last;

    n = work->count - 3;
    for (i = 0; i < work->count - 1; i++) {
        if (work->index == i) {
            psStatusDrawSprite(base[n] + i * step[n], 0xa, 0.0f, work->drawAlpha | 0xffffff00, 0x18, 0, 0, 0.0f, 1.0f, 1.0f, work->spriteA);
            psStatusDrawSprite(base[n] + i * step[n], 8, 0.0f, work->drawAlpha | 0xffffff00, i * 2 + 0x1a, 0, 0, 0.0f, 1.0f, 1.0f, work->spriteA);
        } else {
            psStatusDrawSprite(base[n] + i * step[n], 0xa, 0.0f, work->drawAlpha | 0xffffff00, 0x17, 0, 0, 0.0f, 1.0f, 1.0f, work->spriteA);
            psStatusDrawSprite(base[n] + i * step[n], 8, 0.0f, work->drawAlpha | 0xffffff00, i * 2 + 0x19, 0, 0, 0.0f, 1.0f, 1.0f, work->spriteA);
        }
    }
    last = work->count - 1;
    if (work->index == last) {
        psStatusDrawSprite(base[n] + last * step[n], 0xa, 0.0f, work->drawAlpha | 0xffffff00, 0x18, 0, 0, 0.0f, 1.0f, 1.0f, work->spriteA);
        psStatusDrawSprite(base[n] + last * step[n], 8, 0.0f, work->drawAlpha | 0xffffff00, 0x26, 0, 0, 0.0f, 1.0f, 1.0f, work->spriteA);
        return;
    }
    psStatusDrawSprite(base[n] + last * step[n], 0xa, 0.0f, work->drawAlpha | 0xffffff00, 0x17, 0, 0, 0.0f, 1.0f, 1.0f, work->spriteA);
    psStatusDrawSprite(base[n] + last * step[n], 8, 0.0f, work->drawAlpha | 0xffffff00, 0x25, 0, 0, 0.0f, 1.0f, 1.0f, work->spriteA);
}
#pragma opt_loop_invariants reset
#pragma pop
// FUN_003CB050
void psStatusDrawNumberGlyph(s32 x, s32 y, f32 depth, u32 unusedColor, s32 align, s32 index, s32 line, s32 lineCount, void *userData)
{
    FclMiscScreenWork *work = userData;
    s32 offset;

    if (align == 0) {
        offset = y - line * 4;
        psStatusDrawSprite(x, offset, 0.0f, work->drawAlpha | -0x100, index + 2,
                     0, 0, 0.0f, 1.0f, 1.0f, work->spriteC);
    } else {
        offset = y + (lineCount - line) * 4;
        psStatusDrawSprite(x, offset, 0.0f, work->drawAlpha | -0x100, index + 2,
                     0, 0, 0.0f, 1.0f, 1.0f, work->spriteC);
    }
}
static inline void fclMiscDrawScreenFrame(FclMiscScreenWork* work)
{
    psStatusDrawSprite(0, 0, 0.0f, work->drawAlpha | -0x100, 2, 0, 0, 0.0f, 1.0f, 1.0f, work->spriteA);
    psStatusDrawSprite(-0x165, 0xbd, 0.0f, work->drawAlpha | -0x100, 0, 0, 0, -35.0f, 1.0f, 1.0f, work->spriteA);
    psStatusDrawSprite(-0x61, 0xbd, 0.0f, work->drawAlpha | -0x100, 1, -0x104, 0, -35.0f, 1.0f, 1.0f, work->spriteA);
}

/* Low-layer draw callback of the psStatus screen for the Velvet Room fusion (facility 2).
 * Draws only the screen frame. */
// FUN_003CB100
void psStatusDrawLowCombine(FclMiscScreenWork* work)
{
    fclMiscDrawScreenFrame(work);
}

static inline void fclMiscDrawStatusKindLabels(FclMiscScreenWork *work)
{
    switch (work->facility) {
    case 0:
    case 1:
    case PS_STATUS_FACILITY_ANTIQUE:
        psStatusDrawSprite(0x2a, 0xc, 0.0f, work->drawAlpha | -0x100, 2, 0, 0, 0.0f, 1.0f, 1.0f, work->spriteB);
        psStatusDrawSprite(0x207, 0xc, 0.0f, work->drawAlpha | -0x100, 3, 0, 0, 0.0f, 1.0f, 1.0f, work->spriteB);
        break;
    case PS_STATUS_FACILITY_COMBINE:
    case PS_STATUS_FACILITY_BOOK:
        psStatusDrawSprite(0x16, 0xc, 0.0f, work->drawAlpha | -0x100, 0x15, 0, 0, 0.0f, 1.0f, 1.0f, work->spriteA);
        psStatusDrawSprite(0x21b, 0xc, 0.0f, work->drawAlpha | -0x100, 0x16, 0, 0, 0.0f, 1.0f, 1.0f, work->spriteA);
        break;
    }
}

typedef void (*FclMiscCampStatusDraw)(CampVec2 position, f32 alpha,
                                      const CampStatPreview *preview, DatPersonaWork *persona, s32 fade);

static inline void fclMiscDrawStatusBackdrop(FclMiscScreenWork *work)
{
    psStatusDrawSprite(0, 0x25, 0.0f, work->drawAlpha | -0x100, 5, 0, 0, 0.0f, 1.0f, 1.0f, work->spriteA);
    psStatusDrawSprite(0x16b, 0x25, 0.0f, work->drawAlpha | -0x100, 6, 0, 0, 0.0f, 1.0f, 1.0f, work->spriteA);
    psStatusDrawSprite(0, 0x62, 0.0f, work->drawAlpha | -0x100, 4, 0, 0, 0.0f, 1.0f, 1.0f, work->spriteA);
    psStatusDrawSprite(0, 0, 0.0f, work->drawAlpha | -0x100, 3, 0, 0, 0.0f, 1.0f, 1.0f, work->spriteA);
    h_campPersonaDispCtlDraw(work->drawTask);
}

#define FCL_MISC_DRAW_STATUS_PREVIEW(work, draw, position) \
    do { \
        fclMiscClearStatusOrigin(&(position)); \
        if ((work->flags & 2) != 0) { \
            f32 depth = 0.0f; \
            s16 fade = work->drawAlpha; \
            h_campStatusDrawPersonaCardNoValues(position, depth, &work->preview, &work->preview.persona, fade); \
        } else { \
            f32 depth = 0.0f; \
            s16 fade = work->drawAlpha; \
            draw(position, depth, &work->preview, &work->preview.persona, fade); \
        } \
    } while (0)

static inline void fclMiscDrawStatusBody(FclMiscScreenWork *work, FclMiscCampStatusDraw draw)
{
    CampVec2 position;

    fclMiscDrawStatusBackdrop(work);
    FCL_MISC_DRAW_STATUS_PREVIEW(work, draw, position);
}

static inline void fclMiscDrawStatusDecorations(FclMiscScreenWork *work)
{
    if (work->spriteB != 0) {
        psStatusDrawSprite(0xaa, 8, 0.0f, work->drawAlpha | -0x100, 0, 0, 0, 0.0f, 1.0f, 1.0f, work->spriteB);
        psStatusDrawSprite(0x178, 8, 0.0f, work->drawAlpha | -0x100, 1, 0, 0, 0.0f, 1.0f, 1.0f, work->spriteB);
    }
}

static inline void fclMiscDrawSocialLinkBonus(FclMiscScreenWork *work)
{
    char text[8];
    u16 personaId = work->preview.persona.id;
    if (personaId != 0 && work->preview.bonusExperience != 0) {
        s16 rank = datGetSocialLinkLevel(datFindSocialLinkByArcana(gPersonaTable[personaId].arcana));
        psStatusDrawSprite(0x169, 0xc9, 0.0f, work->drawAlpha | -0x100, 0, 0, 0, 0.0f, 1.0f, 1.0f, work->spriteC);
        sprintf(text, sFclStatusRankFormat, rank);
        fclDrawSpriteDrawNumberText(0x20e, 0xc7, 0.0f, work->drawAlpha | -0x100, 0, text, 0, 0x17, psStatusDrawNumberGlyph, work);
        sprintf(text, sFclStatusBonusFormat, work->preview.bonusExperience);
        fclDrawSpriteDrawNumberText(0x264, 0xfc, 0.0f, work->drawAlpha | -0x100, 1, text, 1, 0x1b, psStatusDrawNumberGlyph, work);
    }
}

// FUN_003CB1F0
void psStatusDrawHighCombine(FclMiscScreenWork *work)
{
    fclMiscDrawStatusBody(work, h_campStatusDrawPersonaCard);
    switch (work->labelMode) {
    case 0:
        psStatusDrawSprite(0xc1, 8, 0.0f, work->drawAlpha | -0x100, 0x14, 0, 0, 0.0f, 1.0f, 1.0f, work->spriteA);
        fclMiscDrawSocialLinkBonus(work);
        break;
    case 1:
        fclMiscDrawStatusKindLabels(work);
        psStatusDrawSprite(0xc1, 8, 0.0f, work->drawAlpha | -0x100, 0x14, 0, 0, 0.0f, 1.0f, 1.0f, work->spriteA);
        break;
    case PS_LABEL_MODE_COMBINE_CONFIRM:
        fclMiscDrawStatusKindLabels(work);
        psStatusDrawTabStrip(work);
        fclMiscDrawSocialLinkBonus(work);
        break;
    }
}
// FUN_003CB960
void psStatusDrawLowBook(FclMiscScreenWork* work)
{
    fclMiscDrawScreenFrame(work);
}
/* The preview and comparison tab edges at 007CD708 and 007CD710. */
static s16 sFclStatusPreviewTabX[4] = {149, 341, 270, 462};
static s16 sFclStatusCompareTabX[4] = {121, 329, 283, 491};

/* Draw the two tab edges and the current tab label using this layout. */
#define FCL_DRAW_STATUS_TABS(layout, activeLeft, activeRight, activeText, idleLeft, idleRight, idleText) \
    do { \
        s16 positions[4]; \
        s32 i; \
        s16 leftFirst = layout[0]; \
        s16 leftSecond = layout[1]; \
        s16 rightFirst = layout[2]; \
        s16 rightSecond = layout[3]; \
        positions[0] = leftFirst; \
        positions[1] = leftSecond; \
        positions[2] = rightFirst; \
        positions[3] = rightSecond; \
        for (i = 0; i < work->count; i++) { \
            if (work->index == i) { \
                s32 labelIndex = i * 2; \
                s16 *entry = &positions[i]; \
                s16 x = entry[0]; \
                psStatusDrawSprite(x, 10, 0.0f, work->drawAlpha | -0x100, activeLeft, 0, 0, 0.0f, 1.0f, 1.0f, work->spriteA); \
                psStatusDrawSprite(entry[2], 10, 0.0f, work->drawAlpha | -0x100, activeRight, 0, 0, 0.0f, 1.0f, 1.0f, work->spriteA); \
                psStatusDrawSprite(x, 10, 0.0f, work->drawAlpha | -0x100, labelIndex + activeText, 0, 0, 0.0f, 1.0f, 1.0f, work->spriteA); \
            } else { \
                s32 labelIndex = i * 2; \
                s16 *entry = &positions[i]; \
                s16 x = entry[0]; \
                psStatusDrawSprite(x, 10, 0.0f, work->drawAlpha | -0x100, idleLeft, 0, 0, 0.0f, 1.0f, 1.0f, work->spriteA); \
                psStatusDrawSprite(entry[2], 10, 0.0f, work->drawAlpha | -0x100, idleRight, 0, 0, 0.0f, 1.0f, 1.0f, work->spriteA); \
                psStatusDrawSprite(x, 10, 0.0f, work->drawAlpha | -0x100, labelIndex + idleText, 0, 0, 0.0f, 1.0f, 1.0f, work->spriteA); \
            } \
        } \
    } while (0)

#pragma push
// measured: psStatusDrawHighBook nd 64 -> 0; stage the tab positions before filling
// the arrays, without holding a shared sprite scale across calls.
#pragma opt_propagation off
#pragma opt_pulloutconstants off
// FUN_003CBA50
void psStatusDrawHighBook(FclMiscScreenWork *work)
{
    CampVec2 position;

    switch (work->labelMode) {
    case PS_LABEL_MODE_BOOK_DETAIL:
        if (work->index == 1) {
            fclMiscDrawStatusBackdrop(work);
            FCL_MISC_DRAW_STATUS_PREVIEW(work, h_campStatusDrawPersonaCard, position);
            fclMiscDrawStatusKindLabels(work);
            FCL_DRAW_STATUS_TABS(sFclStatusPreviewTabX, 0x33, 0x35, 0x37,
                                 0x32, 0x34, 0x36);
        } else {
            psStatusDrawSprite(0, 0, 0.0f, work->drawAlpha | -0x100, 3, 0, 0, 0.0f, 1.0f, 1.0f, work->spriteA);
            fclMiscDrawStatusKindLabels(work);
            FCL_DRAW_STATUS_TABS(sFclStatusPreviewTabX, 0x33, 0x35, 0x37,
                                 0x32, 0x34, 0x36);
        }
        break;
    case PS_LABEL_MODE_BOOK_REGISTER:
        /* Retail draws the comparison panel on both paths (003CC2F8–003CCBFC). */
        if (work->index == 1) {
            fclMiscDrawStatusBackdrop(work);
            psStatusDrawComparePreview(work);
            fclMiscDrawStatusKindLabels(work);
            FCL_DRAW_STATUS_TABS(sFclStatusCompareTabX, 0x45, 0x34, 0x47,
                                 0x46, 0x35, 0x48);
        } else {
            fclMiscDrawStatusBackdrop(work);
            psStatusDrawComparePreview(work);
            fclMiscDrawStatusKindLabels(work);
            FCL_DRAW_STATUS_TABS(sFclStatusCompareTabX, 0x45, 0x34, 0x47,
                                 0x46, 0x35, 0x48);
        }
        break;
    default:
        psStatusDrawSprite(0xc1, 8, 0.0f, work->drawAlpha | -0x100, 0x14, 0, 0, 0.0f, 1.0f, 1.0f, work->spriteA);
        break;
    }
}
#pragma pop
#pragma opt_propagation reset
#pragma opt_pulloutconstants reset

#undef FCL_DRAW_STATUS_TABS
#undef FCL_MISC_DRAW_STATUS_PREVIEW

// FUN_003CCC30
void psStatusDrawLowAntique(void)
{
}

// FUN_003CCC40
void psStatusDrawHighAntique(FclMiscScreenWork *work)
{
    fclMiscDrawScreenFrame(work);
    fclMiscDrawStatusBody(work, h_campStatusDrawPersonaCardTotalStats);
    fclMiscDrawStatusDecorations(work);
    if (work->labelMode == 1) {
        fclMiscDrawStatusKindLabels(work);
    }
}
// Retail sibling at 0x3cd0a0: standalone jr $ra nullsub.
// FUN_003CD0A0
void psStatusDrawLowBattle(void)
{
}

// FUN_003CD0B0
void psStatusDrawHighBattle(FclMiscScreenWork *work)
{
    fclMiscDrawScreenFrame(work);
    fclMiscDrawStatusBody(work, h_campStatusDrawPersonaCard);
    fclMiscDrawStatusDecorations(work);
    if (work->labelMode == 1) {
        fclMiscDrawStatusKindLabels(work);
    }
    if (work->spriteB != 0) {
        psStatusDrawSprite(0x1d4, 0x1a1, 0.0f, work->drawAlpha | -0x100, 0xd, 0, 0, 0.0f, 1.0f, 1.0f, work->spriteB);
        psStatusDrawSprite(0x231, 0x1a1, 0.0f, work->drawAlpha | -0x100, 0xe, 0, 0, 0.0f, 1.0f, 1.0f, work->spriteB);
    }
}
// Retail sibling at 0x3cd590: standalone jr $ra nullsub.
// FUN_003CD590
void psStatusDrawLowShuffle(void)
{
}
// FUN_003CD5A0
void psStatusDrawHighShuffle(FclMiscScreenWork *work)
{
    fclMiscDrawScreenFrame(work);
    fclMiscDrawStatusBody(work, h_campStatusDrawPersonaCard);
    fclMiscDrawStatusDecorations(work);
    if (work->labelMode == 1) {
        fclMiscDrawStatusKindLabels(work);
    }
}
// FUN_003CDA00


void* psModelDummyUpdateTask(KwlnTask* task)
{
  Model* model;

  model = kwlnTaskGetWorkData(task);
  if (mdlStreamRead(model) != 0) {
    mdlDestroy(model);
    return KWLNTASK_STOP;
  }
  return KWLNTASK_CONTINUE;
}
// W447 argument-materialisation ordering: scoped handle/firstArg locals preserve retail's lhu, zero, pointer setup for both calls.

#pragma push
/* W389 sweep: opt_propagation off measured nd20/obj320 -> nd12/obj320 (window 320). */
#pragma opt_propagation off
// FUN_003CDA60
KwlnTask* psModelCreateTask(KwlnTask* parent, s32 kind)
{
  FclMiscEffectWork* work;
  RwV3d rotation = {0.0f, 0.0f, 500.0f};
  RwV3d translation = {0.0f, 1.0f, 0.0f};
  RwRGBA color = {255, 255, 255, 255};

  work = (FclMiscEffectWork*)RwMalloc(0x100, 0x40000);
  memset(work,0,0x100);
  work->personaId = 0;
  work->state = 1;
  RwMatrixRotate(&work->matrix40, &translation, 180.0f, rwCOMBINEREPLACE);
  RwMatrixTranslate(&work->matrix40,&rotation,rwCOMBINEPOSTCONCAT);
  work->color = color;
  datPsModelGetAmbientColor(0, (u16)work->personaId, &work->ambientColor);
  datPsModelGetDirectionalColor(0, (u16)work->personaId, &work->directionalColor);
  return kwlnTaskCreate(parent,"psModel",KWLN_PRIO_3D_ON_2D_DRAW_BEGIN_MINUS_1,
                psModelUpdateTask,psModelDestroyTask,work);
}
#pragma opt_propagation reset
#pragma pop
/* Switch the psModel task to another Persona (0 hides the model).
 * Stores the id as the model to show; the loaded model is mdlCreateAndResolvePath(0xb, id) and the lighting/placement
 * tables datPsModelGetAmbientColor / datPsModelGetDirectionalColor / datPsModelGetRecord are indexed with it. */
// FUN_003CDBA0
u32 psModelSetPersona(KwlnTask* task, u16 personaId)
{
    u32 result;
    FclMiscEffectWork* work;
    u32 flags;

    work = kwlnTaskGetWorkData(task);
    if (work == NULL) {
        K_Assert(gFclMiscSourceFile, 0x9e2);
    }
    if (work->personaId == personaId) {
        work->pendingPersonaId = 0;
        result = 0;
    } else {
        flags = work->flags;
        if ((flags & 1) == 0) {
            work->pendingPersonaId = personaId;
            result = 0;
        } else {
            if (personaId != 0) {
                flags &= 0xfffffffe;
                work->flags = flags;
                work->state = 2;
            } else {
                if (work->handle != 0) {
                    mdlDestroy(work->handle);
                    work->handle = 0;
                }
            }
            work->personaId = personaId;
            work->pendingPersonaId = 0;
            result = 1;
        }
    }
    return result;
}

// FUN_003CDC80
u32 psModelIsReady(KwlnTask* task)
{
    FclMiscEffectWork* work;

    work = kwlnTaskGetWorkData(task);
    if (work == NULL) {
        K_Assert(gFclMiscSourceFile, 0xa01);
    }
    return work->flags & PS_MODEL_FLAG_READY;
}
// FUN_003CDCD0
u32 psModelStartAnim(KwlnTask* task, u32 animId, u32 blendFrames, u32 flags)
{
    FclMiscEffectWork* work;
    u32 result;
    /* Retail passes the words untouched: no narrowing to mdlAnimSet's u16/s16 parameters (a floor of the prototype work). */
    extern u32 mdlAnimSet(Model* mdl, u32 slotIdx, u32 id, u32 blendFrameCount, u32 flags);

    work = kwlnTaskGetWorkData(task);
    if (work == NULL) {
        K_Assert(gFclMiscSourceFile, 0xa08);
    }
    if ((work->flags & PS_MODEL_FLAG_READY) == 0) {
        result = 0;
    } else {
        result = mdlAnimSet(work->handle, 0, animId, blendFrames, flags);
    }
    return result;
}
// FUN_003CDD80
u8 psModelIsAnimEnded(KwlnTask* task)
{
    u8 result;
    FclMiscEffectWork* work;

    work = kwlnTaskGetWorkData(task);
    if (work == NULL) {
        K_Assert(gFclMiscSourceFile, 0xa10);
    }
    if ((work->flags & PS_MODEL_FLAG_READY) == 0) {
        result = 1;
    } else {
        result = work->handle->animSlots[0].anim.isAnimEnd == 1;
    }
    return result;
}
// FUN_003CDE00
void psModelAddFlags(KwlnTask* task, s32 flags)
{
    FclMiscEffectWork* work;

    work = kwlnTaskGetWorkData(task);
    if (work == NULL) {
        K_Assert(gFclMiscSourceFile, 0xa18);
    }
    work->flags |= flags << 0x10;
}
// FUN_003CDE70
void psModelClearFlags(KwlnTask* task, s32 flags)
{
    FclMiscEffectWork* work;

    work = kwlnTaskGetWorkData(task);
    if (work == NULL) {
        K_Assert(gFclMiscSourceFile, 0xa1e);
    }
    work->flags &= ~(flags << 0x10);
}
// FUN_003CDEE0
void psModelSetPlacementGroup(KwlnTask* task, u16 value)
{
    FclMiscEffectWork* work;

    work = kwlnTaskGetWorkData(task);
    if (work == NULL) {
        K_Assert(gFclMiscSourceFile, 0xa26);
    }
    work->placementGroup = value;
}
// FUN_003CDF40
void psModelFadeColor(KwlnTask* task, RwRGBA* color, s32 frames)
{
    FclMiscEffectWork* work;

    work = kwlnTaskGetWorkData(task);
    if (work == NULL) {
        K_Assert(gFclMiscSourceFile, 0xa51);
    }
    if (frames == 0) {
        work->colorFade.start = *color;
        work->colorFade.target = work->colorFade.start;
        work->color = work->colorFade.target;
    } else {
        work->colorFade.target = *color;
        work->colorFade.start = work->color;
    }
    work->colorFade.elapsed = 0;
    work->colorFade.duration = frames;
}
// FUN_003CE060
void psModelFadeAmbientLight(KwlnTask* task, RwRGBAReal* value, s32 frames)
{
    FclMiscEffectWork* work;

    work = kwlnTaskGetWorkData(task);
    if (work == NULL) {
        K_Assert(gFclMiscSourceFile, 0xa61);
    }
    if (frames == 0) {
        work->ambientFade.start = *value;
        work->ambientFade.target = work->ambientFade.start;
        work->ambientColor = work->ambientFade.target;
    } else {
        work->ambientFade.target = *value;
        work->ambientFade.start = work->ambientColor;
    }
    work->ambientFade.elapsed = 0;
    work->ambientFade.duration = frames;
}
// FUN_003CE180
void psModelFadeDirectionalLight(KwlnTask* task, RwRGBAReal* value, s32 frames)
{
    FclMiscEffectWork* work;

    work = kwlnTaskGetWorkData(task);
    if (work == NULL) {
        K_Assert(gFclMiscSourceFile, 0xa77);
    }
    if (frames == 0) {
        work->directionalFade.start = *value;
        work->directionalFade.target = work->directionalFade.start;
        work->directionalColor = work->directionalFade.target;
    } else {
        work->directionalFade.target = *value;
        work->directionalFade.start = work->directionalColor;
    }
    work->directionalFade.elapsed = 0;
    work->directionalFade.duration = frames;
}












extern u32 datGetPersonaModelKind(u32 id);
/* Per-frame update of the psModel task: load the Persona model, step the fades and render it.
 * State 1-3 destroy the old model and stream the new one (mdlCreateAndResolvePath(0xb, personaId)), then state 4
 * steps the colour and the two light fades and calls psModelRender to draw. */
// FUN_003CE2A0
void* psModelUpdateTask(KwlnTask *task)
{
    FclMiscEffectWork *work = kwlnTaskGetWorkData(task);
    u8 scratch[8] = {0}; /* retail zero-fills an 8-byte local here; nothing reads it */
    FclMiscColorFade *colorFade;
    FclMiscLightFade *ambientFade;
    FclMiscLightFade *directionalFade;

    switch (work->state) {
    case 1:
        work->state = 2;
    case PS_MODEL_STATE_REPLACE:
        if (work->handle != 0) {
            mdlDestroy(work->handle);
        }
        if (work->personaId == 0) {
            work->state = 4;
            work->flags |= PS_MODEL_FLAG_READY;
        } else {
            work->handle = mdlCreateAndResolvePath(MODEL_TYPE_PERSONAFCL, (u16)work->personaId, 0);
            work->state = 3;
    case PS_MODEL_STATE_STREAM:
            if (mdlStreamRead(work->handle) != 0) {
                mdlSetEffectLayer(work->handle, MDL_EFFECT_LAYER_IMMEDIATE);
                work->state = 4;
                work->flags |= PS_MODEL_FLAG_READY;
                if (work->pendingPersonaId != 0) {
                    psModelSetPersona(task, work->pendingPersonaId);
                } else {
                    work->handle->flags &= ~MDL_FLAG_FOG;
                    mdlSetSpecialTransparency(work->handle);
                    switch ((u16)datGetPersonaModelKind(work->personaId)) {
                    case 2:
                        work->handle->flags |= MDL_FLAG_UNK200;
                        break;
                    case 4:
                        mdlClearSpecialTransparency(work->handle);
                        break;
                    case 8:
                        break;
                    }
                    datPsModelGetAmbientColor(0, (u16)work->personaId, &work->ambientColor);
                    datPsModelGetDirectionalColor(0, (u16)work->personaId, &work->directionalColor);
                }
            }
        }
        break;
    case PS_MODEL_STATE_UPDATE:
        if ((work->flags & PS_MODEL_FLAG_READY) && (work->flags & PS_MODEL_FLAG_ENABLE_FADE_AND_DRAW)) {
            colorFade = &work->colorFade;
            if (work->colorFade.elapsed < work->colorFade.duration) {
                colorFade->elapsed = work->colorFade.elapsed + 1;
                work->color.r = colorFade->start.r + (f32)(colorFade->elapsed * (colorFade->target.r - colorFade->start.r)) / (f32)colorFade->duration;
                work->color.g = colorFade->start.g + (f32)(colorFade->elapsed * (colorFade->target.g - colorFade->start.g)) / (f32)colorFade->duration;
                work->color.b = colorFade->start.b + (f32)(colorFade->elapsed * (colorFade->target.b - colorFade->start.b)) / (f32)colorFade->duration;
                work->color.a = colorFade->start.a + (f32)(colorFade->elapsed * (colorFade->target.a - colorFade->start.a)) / (f32)colorFade->duration;
            }
            ambientFade = &work->ambientFade;
            if (work->ambientFade.elapsed < work->ambientFade.duration) {
                ambientFade->elapsed = work->ambientFade.elapsed + 1;
                work->ambientColor.r = ambientFade->start.r + (f32)ambientFade->elapsed * (ambientFade->target.r - ambientFade->start.r) / (f32)ambientFade->duration;
                work->ambientColor.g = ambientFade->start.g + (f32)ambientFade->elapsed * (ambientFade->target.g - ambientFade->start.g) / (f32)ambientFade->duration;
                work->ambientColor.b = ambientFade->start.b + (f32)ambientFade->elapsed * (ambientFade->target.b - ambientFade->start.b) / (f32)ambientFade->duration;
                work->ambientColor.a = ambientFade->start.a + (f32)ambientFade->elapsed * (ambientFade->target.a - ambientFade->start.a) / (f32)ambientFade->duration;
            }
            directionalFade = &work->directionalFade;
            if (work->directionalFade.elapsed < work->directionalFade.duration) {
                directionalFade->elapsed = work->directionalFade.elapsed + 1;
                work->directionalColor.r = directionalFade->start.r + (f32)directionalFade->elapsed * (directionalFade->target.r - directionalFade->start.r) / (f32)directionalFade->duration;
                work->directionalColor.g = directionalFade->start.g + (f32)directionalFade->elapsed * (directionalFade->target.g - directionalFade->start.g) / (f32)directionalFade->duration;
                work->directionalColor.b = directionalFade->start.b + (f32)directionalFade->elapsed * (directionalFade->target.b - directionalFade->start.b) / (f32)directionalFade->duration;
                work->directionalColor.a = directionalFade->start.a + (f32)directionalFade->elapsed * (directionalFade->target.a - directionalFade->start.a) / (f32)directionalFade->duration;
            }
            psModelRender(work);
        }
        break;
    }
    return KWLNTASK_CONTINUE;
}
extern RwCamera* RwCameraSetViewOffset(RwCamera* camera, const RwV2d* offset);
#include "Main/datPsModel.h"
#include "libc.h"
#include "nmMesWindow.h"
#include "h_cdvdFiles.h"
/* Render the Persona model of a psModel task with its private camera view and lighting, then restore the shared camera/lights. */
// FUN_003CEA50
s32 psModelRender(FclMiscEffectWork *work)
{
    RwRGBA color;
    RwV2d cameraOffset;
    RwV2d viewOffset;
    RwV3d axis;
    RwRGBAReal ambientColor;
    RwRGBAReal directionalColor;
    RwMatrix directionalMatrix;
    RwMatrix lightMatrix;
    RtQuat quat;
    RwMatrix modelMatrix;
    FclMiscEffectRecord record;
    RwMatrix *frameMatrix;
    f32 fov;

    fov = K_View_GetFov(kwlnGetMainCamera());
    ambientColor = kwlnGetAmbientLight()->color;
    directionalColor = kwlnGetDirectionalLight()->color;
    cameraOffset = kwlnGetMainCamera()->viewOffset;
    directionalMatrix = ((RwFrame *)kwlnGetDirectionalLight()->object.object.parent)->modelling;
    quat = sPsModelLightRotationInitializer;
    axis = sPsModelYawAxis;
    {
        RwV3d offset = {0};
        RwV3d scale = sFclMiscUnitScale;

        frameMatrix = &((RwFrame *)kwlnGetMainCamera()->object.object.parent)->modelling;
        K_View_SetFov(kwlnGetMainCamera(), 40.0f);
        RpLightSetColor(kwlnGetAmbientLight(), &work->ambientColor);
        RpLightSetColor(kwlnGetDirectionalLight(), &work->directionalColor);
        datPsModelGetLightRotation(0, work->personaId, &quat);
        RtQuatConvertToMatrix(&quat, &lightMatrix);
        RwMatrixMultiply(&lightMatrix, &lightMatrix, frameMatrix);
        RwFrameTransform((RwFrame *)kwlnGetDirectionalLight()->object.object.parent, &lightMatrix, rwCOMBINEREPLACE);
        kwlnGetDirectionalLight()->object.object.flags = 3;
        kwlnGetDirectionalLight();
        RpWorldRemoveLight(kwlnGetWorld(gCurrWorldIdx), kwlnGetSecondaryLight());
        datPsModelGetRecord(work->placementGroup, work->personaId, &record);
        viewOffset.x = (f32)record.viewOffsetX / 640.0f;
        viewOffset.y = (f32)record.viewOffsetY / 448.0f;
        offset.x = (f32)(work->offset[0] + record.offset[0]);
        offset.y = (f32)(work->offset[1] + record.offset[1]);
        offset.z = (f32)(work->offset[2] + record.offset[2]);
        scale.x = scale.y = scale.z = work->scale + record.scale; /* retail stores z, y, x from one sum: the chain */
        memcpy(&color, &work->color, 4);
        color.a = color.a * record.opacity / 255;
        modelMatrix = work->matrix40;
        RwMatrixRotate(&modelMatrix, &axis, record.angle, rwCOMBINEPRECONCAT);
        RwMatrixTranslate(&modelMatrix, &offset, rwCOMBINEPOSTCONCAT);
        RwMatrixMultiply(&modelMatrix, &modelMatrix, frameMatrix);
        mdlTransform(work->handle, &modelMatrix, rwCOMBINEREPLACE);
        mdlScale(work->handle, &scale, rwCOMBINEPRECONCAT);
        mdlSetColor(work->handle, &color);
        RwCameraSetViewOffset(kwlnGetMainCamera(), &viewOffset);
        if (RwCameraBeginUpdate(kwlnGetMainCamera()) != NULL) {
            RwRenderStateSet(6, 1);
            RwRenderStateSet(8, 1);
            RwRenderStateSet(0xe, 0);
            RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void *)0x44);
            RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void *)0x717fb);
            mdlDraw(work->handle);
            RwCameraEndUpdate(kwlnGetMainCamera());
        } else {
            K_Assert(gFclMiscSourceFile, 0xb2d);
        }
        K_View_SetFov(kwlnGetMainCamera(), fov);
        RpLightSetColor(kwlnGetAmbientLight(), &ambientColor);
        RpLightSetColor(kwlnGetDirectionalLight(), &directionalColor);
        RwFrameTransform((RwFrame *)kwlnGetDirectionalLight()->object.object.parent, &directionalMatrix, rwCOMBINEREPLACE);
        kwlnGetDirectionalLight()->object.object.flags = 3;
        kwlnGetDirectionalLight();
        RwCameraSetViewOffset(kwlnGetMainCamera(), &cameraOffset);
    }
    return 0;
}
// FUN_003cf080
void psModelDestroyTask(KwlnTask* task)
{
    FclBankTaskWork* work;

    work = kwlnTaskGetWorkData(task);
    if (work->child != 0) {
        if (mdlStreamRead(work->child) != 0) {
            mdlDestroy(work->child);
        } else {
            kwlnTaskCreate(0, "psModel_dummy", KWLN_PRIO_3D_ON_2D_DRAW_BEGIN_MINUS_1, psModelDummyUpdateTask, 0, work->child);
        }
    }
    RwFree(work);
}




extern f32 cosf(f32);


/* FUSION_PROTOS */









void* nmSeqNodeGetWork(NmNode* node);
void* nmSeqGetExtra();

void nmCmdListRequestCloseAndFinish(NmContext* ctx);


u32 nmSeqUpdate(NmContext* ctx);

void fclDestroyMessage(void);
NmNode* nmSeqCreateNode(NmContext* ctx, u32 id, const NmNodeDesc* desc, u16 delayFrames, u16 lingerFrames);
void** nmSeqNodeGetWorkSlot(NmNode* node);
NmNode* nmCmdListGetConfirmed(NmContext* ctx);
NmNode* nmListCursorToTail(NmContext* ctx, NmList* list);
u32 nmListSetCursor(NmContext* ctx, NmList* list, NmNode* cursor);
void nmCmdListRequestCloseAndFinish(NmContext* ctx);



















/* Removing this loses fclCombineUpdateTask (MATCH nd0 -> MISMATCH nd19) - measured W161. */


































// HARVESTED 3D-42FF


                                                  /* size = 0x2E70 */
