




u32 itfMesMng003a3da0(s32 handle);
s32 FUN_0017d800(void);






extern FclBankManager* gFclBankManager; // 0x7ce680











s32 mdlStreamRead(s32);
void mdlDestroy(u32);
s32 FUN_00195540();
extern void H_Dbprt_FmtLog(const char* fmt, ...);


s32 datGetFlag(s32 flagId);
/* FUSION_GLOBALS */



// Same body as FUN_003c8770. Retail inlines it into FUN_003c8b50 and calls FUN_003c8770 out of line from FUN_003c89a0.
static inline void FclMiscRequestSlot(FclAssistManager* work, s32 index)
{
  FclAssistSlot* slot;

  if (work == 0) {
    K_Assert("fclMisc.c", 0x3eb);
  }
  if (index < 0 || index > 0xb) {
    K_Assert("fclMisc.c", 0x3ec);
  }
  slot = &work->slots[index];
  slot->flags |= 4;
}

// Whether the sprite set of a slot is loaded. Retail inlines it into FUN_003c8b50.
static inline u32 FclMiscSlotLoaded(FclAssistManager* work, s32 index)
{
  FclAssistSlot* slot;

  if (work == 0) {
    K_Assert("fclMisc.c", 0x3e3);
  }
  slot = &work->slots[index];
  return slot->flags & 2;
}

// Constructor of a handle: retail inlines it wherever a handle is set up
static inline void FclMiscHandleReset(NmMesWindow* h)
{
  if (h != 0) {
    h->handle = -1;
    h->openState = 0;
    h->paused = 0;
    h->string = -1;
    h->flag = 1;
    h->animFlag = 1;
  }
}

/* FUSION_EXACT_PROTOS */










typedef struct FclMisc9850Work
{
    s32 facility;
    s32 active;
    u8 reserved08[4];
    s16 width;
    s16 height;
    u8 reserved10[8];
    s32 status;
    u8 reserved1c[0xa8];
    KwlnTask* drawHandle;
    u8 reservedc8[4];
    u32 battlePackage;
    u8 reservedd0[0xc];
    u32 initialData[3];
    u8 reservede8[4];
} FclMisc9850Work;
void FUN_00133180(CampVec2 position, f32 alpha, const CampStatPreview *preview,
                  DatPersonaWork *persona, s32 fade);
void FUN_001332f0(CampVec2 position, f32 alpha, void *unused,
                  DatPersonaWork *persona, s32 fade);
void FUN_00133460(CampVec2 position, f32 alpha, const CampStatPreview *preview,
                  DatPersonaWork *persona, s32 fade);
void FUN_00133a80(KwlnTask *task);
extern f32 sinf(f32 angle);
extern s8 datGetSocialLinkLevel(s16 socialLink);
static char sFclStatusRankFormat[4] = "%d";
static char sFclStatusBonusFormat[4] = "%6d";
void func_00106fb0(s16 index, RwV2d position);
void func_00106e90(s16 index, u8 alpha);
void func_00106f60(s16 index, s16 value);


#define CONCAT13(a,b) ((((u32)(a) & 0xffu) << 24) | ((u32)(b) & 0x00ffffffu))

void FUN_00133b40(KwlnTask *task, u32 mode);
u32 FUN_00133b70(KwlnTask *task);
void FUN_00133b80(KwlnTask *task, u32 personaId, u32 mode);

extern u32 gp0xffffaa08;

#ifndef CONCAT44
#define CONCAT44(hi,lo) ((((u64)(hi)) << 32) | (u32)(lo))
#endif
extern char DAT_006a3e18[];
extern void func_00106860(s16 index, s16 characterId, s16 layer, s16 variant);
extern void func_00106ec0(s16 index, u32 drawMiddleLayer);
extern void func_00106f30(s16 index, u32 drawTopLayer);
extern char sBankNoFmt[]; /* BankNo:%d\n */

extern RtQuat DAT_006a4240;
static const RwV3d sFclMiscAssistAxis = { 0.0f, 1.0f, 0.0f }; // 006a4250
static const RwV3d sFclMiscUnitScale = { 1.0f, 1.0f, 1.0f }; // 006a4260
/* Two assist handles of the facility menu (the second is the one func_003c9790 drives). */
extern KwlnTask* h_campPersonaCreateDispCtlDrawTask(KwlnTask* parent, u32 priority, f32 alpha, u32 personaId, u32 mode);

extern u8 sPsStatusStartFmt[];
extern FclAssistManager* iGpffffb98c;

void* kwlnTaskGetWorkData(KwlnTask* task);
/* Region 0x390000-0x3CFFFF recovered prototypes */
extern void FUN_004c31b0(f32, void *, void *, s32);





void FUN_003cf080(void);
extern void FUN_0016bc80(s32, u16, void *);
extern void FUN_0016bdb0(s32, u16, void *);

extern s32 FUN_003a2580(s32); /* lint: allow H011 -- fclMiscUpdateHandle's "< 0" test uses the full s32 return register. */
extern s32 func_00119a60(s32);
extern void FUN_00100ec0(s32);



/* Region call-cast macros */




// Retail inlines the early-return pending-slot lookup.
static inline FclAssistSlot* FclMiscFindPendingSlot(FclAssistNode* node, s32 index)
{
    for (; node != NULL; node = node->next) {
        FclAssistSlot* slot = node->data;
        if (slot->index == index) {
            return slot;
        }
    }
    return NULL;
}
// FUN_003C8400
u32 FUN_003c8400(FclAssistManager* work, s32 index)
{
    FclAssistSlot* slot;

    if (work == NULL) {
        K_Assert("fclMisc.c", 0x396);
    }
    if (index < 0 || index > 0xb) {
        K_Assert("fclMisc.c", 0x397);
    }
    slot = &work->slots[index];
    if ((slot->flags & 2) == 0) {
        if (FclMiscFindPendingSlot(work->pending->head, index) == NULL) {
            FclAssistNode* node;

            slot->index = index;
            node = (FclAssistNode*)FUN_003c4910((NmContext*)work->pending, work->pending->count + 1, 0);
            if (node == NULL) {
                K_Assert("nmlist.h", 0x50);
            }
            node->data = slot;
            return 1;
        }
    }
    if ((slot->flags & 4) != 0) {
        slot->flags &= ~4;
    }
    return 0;
}
// FUN_003C8550


u32 FUN_003c8550(FclAssistManager* work)
{
  char name[32];
  s32 i;
  u32 loaded;
  u32 resource;
  FclAssistSlot* slot;
  FclAssistSlot* pending;
  FclAssistNode* node;

  if (work == 0) {
    K_Assert("fclMisc.c",0x3ad);
  }
  node = work->pending->head;
  if (node != 0) {
    pending = node->data;
    if (pending->sprite == 0) {
      if (pending->index == 0) {
        sprintf(name,DAT_006a3e18 + 0xc8);
      } else {
        loaded = FUN_0017d800();
        if (loaded != 0) {
        if (pending->index == 1) {
          sprintf(name,DAT_006a3e18 + 0xe8,pending->index);
        } else if (pending->index == 9) {
          sprintf(name,DAT_006a3e18 + 0x108,pending->index);
        } else {
          sprintf(name,DAT_006a3e18 + 0x128,pending->index);
        }
        } else {
          sprintf(name,DAT_006a3e18 + 0x128,pending->index);
        }
      }
      pending->sprite = func_00112370(name);
    } else {
      loaded = H_Maestro_00111f30((s16 *)pending->sprite);
      if (loaded != 0) {
        pending->flags = pending->flags | 2;
        comuDataRemoveAndReleaseNode((NmContext*)work->pending,(NmList*)&work->pending->head,(NmNode*)node);
      }
    }
  }
  slot = work->slots;
  for (i = 0; i < 0xb; i++) {
    resource = slot->flags;
    if ((resource & 4) != 0) {
      if (slot->sprite != 0) {
        loaded = H_Maestro_00111f30((s16 *)slot->sprite);
        if (loaded != 0) {
          slot->flags &= 0xfffffffb;
          slot->flags &= 0xfffffffd;
          func_001124b0(slot->sprite);
          slot->sprite = NULL;
        }
      } else {
        slot->flags &= 0xfffffffb;
        slot->flags &= 0xfffffffd;
      }
    }
    slot++;
  }
  return 0;
}
// FUN_003C8770


u32 FUN_003c8770(FclAssistManager* work, s32 index)
{
  FclAssistSlot* slot;

  K_ASSERT(work != 0, 0x3eb);
  K_ASSERT(index >= 0 && index <= 0xb, 0x3ec);
  slot = &work->slots[index];
  slot->flags |= 4;
  return 0;
}
 
 
// FUN_003C8810
u32 fclMiscPruneLists(FclAssistManager* manager)
{
  FclAssistNode* item;

  item = manager->pending->head;
  while (item != NULL) {
    if (((FclAssistSlot*)item->data)->sprite == 0) {
      item = (FclAssistNode*)comuDataRemoveAndReleaseNode((NmContext*)manager->pending, (NmList*)&manager->pending->head, (NmNode*)item);
    }
    else {
      item = item->next;
    }
  }
  item = manager->entries->head;
  while (item != NULL) {
    if ((((FclMiscRequest*)item->data)->flags & 2) == 0) {
      item = (FclAssistNode*)comuDataRemoveAndReleaseNode((NmContext*)manager->entries, (NmList*)&manager->entries->head, (NmNode*)item);
    }
    else {
      item = item->next;
    }
  }
  return 0;
}

// FUN_003C88D0


void FUN_003c88d0(void)
{
  FclAssistList* list;
  FclAssistManager* work;
  NmMesWindow* handle;

  handle = &gFclMiscHandles[0];
  list = (FclAssistList*)FUN_003c44d0(0xa0, 0, 0, 0);
  work = (FclAssistManager*)list->work;
  work->entries = list;
  list = (FclAssistList*)FUN_003c44d0(0xc, 0, 0, 0);
  work->pending = list;
  work->flags |= 1;
  iGpffffb98c = work;
  FclMiscHandleReset(handle);
  FUN_00194b20(0, "MsgAssist", 0x18bf, FUN_003c89a0, 0, 0);
}




// FUN_003C89A0
u32 FUN_003c89a0(void)
{
    FclAssistManager* work;
    FclAssistNode* node;
    FclMiscRequest* request;
    u32 result;
    s32 i;

    work = iGpffffb98c;
    if ((work->flags & 1U) != 0) {
        if ((work->flags & 2U) != 0) {
            fclMiscPruneLists(iGpffffb98c);
            result = fclMiscPendingIsEmpty();
            if (result != 0) {
                work->flags &= ~2;
                fclMiscSetWord14(0);
                comuDataClearList(work->entries, &work->entries->head);
                for (i = 0; i < 0xb; i++) {
                    FUN_003c8770(work, i);
                }
            }
        } else {
            node = work->entries->head;
            request = node == 0 ? 0 : (FclMiscRequest*)node->data;
            if (request != 0) {
                work->flags &= ~1;
                FUN_003c91b0(&request->handle, request->resource);
                FUN_003c8400(work, 0);
                FUN_003c8400(work, request->slotIndex);
                request->flags |= 2;
                request->flags |= 1;
            }
        }
    }
    node = work->entries->head;
    if (node != 0) {
        request = (FclMiscRequest*)node->data;
        if ((request->flags & 2U) != 0 && FUN_003c8b50(work, request) != 0) {
            work->flags |= 1;
            comuDataRemoveAndReleaseNode((NmContext*)work->entries, (NmList*)&work->entries->head, (NmNode*)node);
        }
    }
    FUN_003c8550(work);
    return 0;
}
/* measured: 003c8b50 nd 8 -> 0 with opt_propagation off */
#pragma push
#pragma opt_propagation off
// FUN_003C8B50
u32 FUN_003c8b50(FclAssistManager* work, FclMiscRequest* request)
{
    s32 slot;

    if ((request->flags & 4) != 0) {
        if ((itfMesMng003a3da0(request->handle.handle) & 0x3300) == 0) {
            fclMiscReleaseHandle(&request->handle);
            if ((work->stateFlags & 1) == 0) {
                FclMiscRequestSlot(work, 0);
            }
            slot = request->slotIndex;
            if ((work->stateFlags & (1 << slot)) == 0) {
                FclMiscRequestSlot(work, slot);
            }
            return 1;
        }
        return 0;
    }
    if ((request->flags & 1) != 0) {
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
            FUN_003c9290(handle, request->slotIndex, request->argA);
        }
    }
    fclMiscUpdateHandle(&request->handle);
    if (fclMiscHandleState(&request->handle) == 0) {
        fclMiscCloseHandle(&request->handle);
        request->flags |= 4;
    }
    return 0;
}
#pragma pop
#pragma opt_propagation reset
// FUN_003C8D80
s32 fclMiscPendingIsEmpty(void)
{
    return ((FclAssistManager *)iGpffffb98c)->pending->head == 0;
}
// FUN_003C8DA0
void fclMiscOrStateFlags(u32 flags)
{
  iGpffffb98c->stateFlags |= flags;
}
// FUN_003C8DC0
void fclMiscSetWord14(u32 value)
{
    ((SceneContext *)iGpffffb98c)->sortCharacters = value;
}
// FUN_003C8DD0
void fclMiscSetStatusCode(u32 code)
{
  iGpffffb98c->source = code;
}
// FUN_003C8DE0


u32 FUN_003c8de0(s32 slotIndex, s32 argA, s32 argB, u16 mode)
{
  FclAssistManager* work;
  FclMiscRequest* request;
  FclAssistNode* node;
  u32 resource;

  work = iGpffffb98c;
  K_ASSERT(work->source != 0, 0x4ae);
  resource = work->source;
  node = (FclAssistNode*)FUN_003c4910((NmContext *)work->entries, work->entries->count + 1, 0x30);
  request = (FclMiscRequest*)node->data;
  request->node = node;
  request->slotIndex = slotIndex;
  request->argA = argA;
  request->argB = argB;
  request->resource = resource;
  request->mode = mode;
  return 0;
}
// FUN_003C8EA0


u16 fclMiscGetRecordCount(void)



{

  return iGpffffb98c->entries->count;

}
// FUN_003C8EC0
u32 fclMiscHasEntry(s32 slotIndex, s32 argA)
{
  FclAssistNode* node;

  node = iGpffffb98c->entries->head;
  while (node != NULL) {
    if (((FclMiscRequest*)node->data)->slotIndex == slotIndex &&
        ((FclMiscRequest*)node->data)->argA == argA) {
      return 1;
    }
    node = node->next;
  }
  return 0;
}
// FUN_003C8F20
void fclMiscSetDoneFlag(void)
{
  iGpffffb98c->flags |= 2;
}
// FUN_003C8F40


void FUN_003c8f40(void)



{
  fclMiscPruneLists(iGpffffb98c);


  return;

}

// FUN_003C8F70


void FUN_003c8f70(void)



{

  func_00109f60(2,0);
  fclMiscCloseActiveHandle();


  return;

}
// FUN_003C8FA0
void fclMiscCloseActiveHandle(void)
{
  FclMiscRequest* request;

  if (iGpffffb98c->entries->head != NULL) {
    request = (FclMiscRequest*)iGpffffb98c->entries->head->data;
    if ((request->flags & 2) != 0) {
      fclMiscCloseHandle(&request->handle);
      request->flags |= 4;
    }
  }
}
// FUN_003C9000
void FUN_003c9000(int x, int y, f32 depth, u8 alpha, int slot, u32 frame, f32 scaleX, f32 scaleY)
{
  FclAssistManager* work;
  MaestroRenderNode* sprite;

  work = (FclAssistManager*)iGpffffb98c;
  if ((work->slots[slot].flags & 2) != 0) {
    sprite = campD8MakeSprite(NULL, work->slots[slot].sprite, frame);
    sprite->x = (float)x;
    sprite->y = (float)y;
    sprite->depth = depth;
    sprite->alphaLoss = 0xff - alpha;
    sprite->xScale = (u16)(4096.0f * scaleX);
    sprite->yScale = (u16)(4096.0f * scaleY);
    campD8SetSprite(sprite, 1);
    campD8SubmitSprite(sprite);
  }
}
// FUN_003C91B0


u8 FUN_003c91b0(NmMesWindow* handle, u32 resource)
{
  s32 id;

  FclMiscHandleReset(handle);
  if (handle->handle < 0) {
    id = FUN_003a2d80(resource);
    handle->handle = id;
    FUN_003a4360(id, 5);
    return 1;
  }
  return 0;
}
// FUN_003C9240
void fclMiscReleaseHandle(NmMesWindow *window)
{
    fclMiscCloseHandle(window);

    if (window->handle >= 0) {
        FUN_003a3060(window->handle);
        window->handle = -1;
        window->openState = 0;
        window->paused = 0;
    }
}
// FUN_003C9290


u32 FUN_003c9290(NmMesWindow* handle, u32 position, u32 size)
{
  if (handle->handle < 0) {
    return 0;
  }
  FUN_003a3e10(handle->handle, 0x200000);
  FUN_003a30c0(handle->handle, size, 0);
  FUN_003a5210(handle->handle, 1, 5, 0x20, 0);
  FUN_003a8600(handle->handle, position);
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
    else if ((window->paused != 0) && (window->openState == 2)) {
        result = 0;
    }
    else {
        result = window->openState;
    }
    return result;
}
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
  case 1:
    if (FUN_003a2580(state) < 0) {
      handle->openState = 2;
    }
    break;
  case 2:
    if (handle->string >= 0) {
      handle->string = -1;
    }
    if (handle->paused == 0) {
      handle->openState = 3;
    }
    break;
  case 3:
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
        FUN_003a25f0(window->handle, 0);
        FUN_003a2a30(window->handle);
        FUN_003a3420(window->handle, 0);
        window->openState = 0;
        result = 1;
    }
    return result;
}
// FUN_003C94E0
u32 func_003c94e0(BmdHeader* bmd)
{
  NmMesWindow* handle;
  s32 id;

  handle = &gFclMiscHandles[1];
  FclMiscHandleReset(handle);
  if (handle->handle < 0) {
    id = itfMesMngInitialize(bmd);
    handle->handle = id;
    FUN_003a4360(id, 6);
    return 1;
  }
  return 0;
}
// FUN_003C9570 NONMATCHING
void FUN_003c9570(s32 window)
{
  // Residual: 4 edits (0.4% of the 532-byte function). The template copies are exact: both locals are plain
  // initialisers, the 24-byte table is the three-pair copy loop and the three heights the lwc1/swc1 copy. What differs
  // is the one load of the preset height: retail builds `(index << 2) + $sp` and adds 0x90 in its own addiu before
  // `lw`, ours folds the 0x90 into the load. The 0-edit spelling was a struct { s32 sizeTable[8]; union { f32 vec[3];
  // s32 raw[3]; } specialValues; } with `source = layout.specialValues.raw + index;` (an untagged float/int overlay and a
  // multi-def pointer): a dual view of one object that this body does not keep.
  int x;
  int width;
  int height;
  int special = 0;
  int index = 0;
  int y;
  int sizeTable[6] = {400, 4, 200, 2, 500, 6};
  int specialHeights[3] = {128, 78, 178};

  if ((short)(width = FUN_003af380()) == -1) {
    special = 1;
    index = FUN_003af390();
    width = sizeTable[index * 2];
    height = sizeTable[index * 2 + 1] * 25;
  }
  else {
    height = FUN_003af390() * 25;
  }

  if ((short)(x = FUN_003af360()) == -1) {
    x = 0x140 - (width >> 1);
  }

  y = FUN_003af370();
  if ((short)y == -1) {
    y = 0xe0 - (height >> 1);
  }

  if (special) {
    FUN_003a3ce0(window,0x4d0,0x4e0);
    index = specialHeights[index];
    FUN_003a8650(window,0,0x408,0,0x2800,index << 3);
    FUN_003a6a80(window,0x254,index + 0x71);
  }
  else {
    FUN_003a3ce0(window,x << 4,y << 3);
    FUN_003a8650(window,x << 4,y << 3,0,width << 4,height << 3);
  }
}
// FUN_003C9790


u8 func_003c9790(u32 resource)
{
  NmMesWindow* handle = &gFclMiscHandles[1];

  if (handle->handle < 0) {
    return 0;
  }
  FUN_003a3e10(handle->handle, 0x200000);
  FUN_003a30c0(handle->handle, resource, 0);
  FUN_003c9570(handle->handle);
  FUN_003a5210(handle->handle, 0, 0, 0x20, 0);
  handle->openState = 1;
  FUN_003a27c0(handle->handle, -1);
  return 1;
}

// FUN_003C9840
int FUN_003c9840(void)
{
  return 0;
}

// FUN_003C9850


KwlnTask *FUN_003c9850(KwlnTask *parent, s32 facility, u16 width, u16 height)
{
  K_ASSERT(facility >= 0 && facility < 5, 0x661);
  {
    const char* packages[5] = { "facility/pss_battle.pak", "facility/pss_shuffle.pak", "facility/pss_combine.pak",
                                "facility/pss_antique.pak", "facility/pss_book.pak" };
    code callbacks[5][3] = { { (code)FUN_003c9840, (code)FUN_003cd0a0, (code)FUN_003cd0b0 },
                             { (code)FUN_003c9840, (code)FUN_003cd590, (code)FUN_003cd5a0 },
                             { (code)FUN_003c9840, (code)FUN_003cb100, (code)FUN_003cb1f0 },
                             { (code)FUN_003c9840, (code)FUN_003ccc30, (code)FUN_003ccc40 },
                             { (code)FUN_003c9840, (code)FUN_003cb960, (code)FUN_003cba50 } };
    FclMisc9850Work* work;
    KwlnTask* task;

    work = (FclMisc9850Work*)RwMalloc(0xec, 0x40000);
    memset(work, 0, 0xec);
    work->active = 1;
    work->facility = facility;
    work->battlePackage = (u32)packages[facility];
    memcpy(work->initialData, callbacks[facility], sizeof(callbacks[0]));
    work->width = width;
    work->height = height;
    if (work->width < 1) {
      work->width = 1;
    }
    if (work->height < 1) {
      work->height = 1;
    }
    work->status = -1;
    task = FUN_00194b20(parent, "psStatus", 10, FUN_003ca230, FUN_003ca6b0, work);
    FUN_00194b20(task, "psStatusDrawLow", 0x1070, FUN_003ca610, 0, work);
    FUN_00194b20(task, "psStatusDrawHigh", 0x18aa, FUN_003ca660, 0, work);
    work->drawHandle = h_campPersonaCreateDispCtlDrawTask(task, 0x1488, 0.0f, 0, -1);
    printf((char*)&gp0xffffaa08, DAT_006a3e18, 0x67c);
    printf((char*)sPsStatusStartFmt);
    H_Dbprt_FmtLog((char*)sPsStatusStartFmt);
    return task;
  }
}
// FUN_003c9ab0
u32 fclMisc003c9ab0(KwlnTask* task)
{
    FclMiscMenuWork* work;

    work = kwlnTaskGetWorkData(task);
    K_ASSERT(work != NULL, 0x683);
    return work->flags & 0x20;
}

// FUN_003c9b00
void fclMisc003c9b00(KwlnTask* task, void* paramA, void* block)
{
    FclMiscMenuWork* work;

    work = kwlnTaskGetWorkData(task);
    if (block != NULL) {
        memcpy(&work->unk_1c, block, 0x54);
    } else {
        memset(&work->unk_1c, 0, 0x54);
    }
    if (paramA != NULL) {
        memcpy(&work->paramA, paramA, 0x34);
    }
}

// FUN_003c9ba0
void fclMisc003c9ba0(KwlnTask* task, void* paramA)
{
    FclMiscMenuWork* work;

    work = kwlnTaskGetWorkData(task);
    K_ASSERT(paramA != NULL, 0x697);
    memcpy(&work->paramA, paramA, 0x34);
}

// FUN_003c9c10
u32 fclMisc003c9c10(KwlnTask* task, void* paramA, void* paramB)
{
    FclMiscMenuWork* work;

    work = kwlnTaskGetWorkData(task);
    K_ASSERT(paramA != NULL && paramB != NULL, 0x69e);
    memcpy(&work->paramA, paramA, 0x34);
    memcpy(&work->paramB, paramB, 0x34);
    if ((work->flags & 0x40) == 0) {
        work->total = (s16)(work->index * work->step);
    }
    work->flags |= 0x40;
    return 1;
}
// FUN_003C9CD0
void fclMesWindowSetUserData(KwlnTask* window, u32 userData)
{
  FclMesWindowWork* work;

  work = kwlnTaskGetWorkData(window);
  work->userData = userData;
}
// FUN_003C9D00
void FUN_003c9d00(KwlnTask* task, u32 flags)
{
    FclMiscMenuWork* work;
    char *message;
    char *source;
    extern u8 sPsStatusSetStateONFmt[];

    work = kwlnTaskGetWorkData(task);
    work->flags |= flags;
    message = (char *)&gp0xffffaa08;
    source = DAT_006a3e18;
    printf(message, source, 0x6b3);
    printf((char*)sPsStatusSetStateONFmt, flags);
    H_Dbprt_FmtLog((const char *)sPsStatusSetStateONFmt, flags);
}
// FUN_003C9D80
void func_003c9d80(KwlnTask* task, u32 flags)
{
    FclMiscMenuWork* work;
    char *message;
    char *source;
    extern u8 sPsStatusSetStateOFFFmt[];

    work = kwlnTaskGetWorkData(task);
    work->flags &= ~flags;
    message = (char *)&gp0xffffaa08;
    source = DAT_006a3e18;
    printf(message, source, 0x6b9);
    printf((char*)sPsStatusSetStateOFFFmt, flags);
    H_Dbprt_FmtLog((const char *)sPsStatusSetStateOFFFmt, flags);
}
// FUN_003C9E00
void FUN_003c9e00(KwlnTask* task, u16 value)
{
    FclMiscMenuWork* work;

    work = kwlnTaskGetWorkData(task);
    work->unk_ea = value;
}
// FUN_003C9E30
void FUN_003c9e30(KwlnTask* task, s8 count, s8 index)
{
    FclMiscMenuWork* work;

    work = kwlnTaskGetWorkData(task);
    work->count = count;
    work->index = index;
}
// FUN_003C9E70
void FUN_003c9e70(KwlnTask* task, s8 value)
{
    s32 limit;
    s32 v;
    FclMiscMenuWork* work;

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
s8 FUN_003c9ee0(KwlnTask* task)
{
    FclMiscMenuWork* work;

    work = kwlnTaskGetWorkData(task);
    return work->index;
}
// FUN_003C9F10
void FUN_003c9f10(KwlnTask* task, s16 value)
{
    FclMiscMenuWork* work;

    work = kwlnTaskGetWorkData(task);
    work->valueC = value;
    if (value == 0) {
        work->valueC = 1;
    }
}
// FUN_003C9F60
void FUN_003c9f60(KwlnTask* task, s16 value)
{
    FclMiscMenuWork* work;

    work = kwlnTaskGetWorkData(task);
    work->valueE = value;
    if (value == 0) {
        work->valueE = 1;
    }
}
// FUN_003C9FB0
void FUN_003c9fb0(KwlnTask* task, s32 unusedA, s32 unusedB)
{
    FclMiscMenuWork* work;

    work = kwlnTaskGetWorkData(task);
    work->step = 0xf;
}
// FUN_003C9FE0


void FUN_003c9fe0(FclMiscScreenWork* work)
{
  HCdvd* archive;
  void* data;
  MaestroBlobNode* spriteSet;
  u32 size;

  archive = work->archive;
  printf((char*)&gp0xffffaa08, DAT_006a3e18, 0x718);
  printf("psStatusSpriteInit 0\n");
  H_Dbprt_FmtLog("psStatusSpriteInit 0\n");
  func_00119a20();
  printf((char*)&gp0xffffaa08, DAT_006a3e18, 0x71a);
  printf("psStatusSpriteInit 1\n");
  H_Dbprt_FmtLog("psStatusSpriteInit 1\n");
  data = H_Cdvd_ArchiveGetFile(archive, 0, &size);
  data = func_00112420(data);
  func_00119a80(6, data);
  data = H_Cdvd_ArchiveGetFile(archive, 1, &size);
  data = func_00112420(data);
  func_00119a80(8, data);
  data = H_Cdvd_ArchiveGetFile(archive, 2, &size);
  data = func_00112420(data);
  func_00119a80(10, data);
  data = H_Cdvd_ArchiveGetFile(archive, 3, &size);
  spriteSet = func_00112420(data);
  work->spriteA = spriteSet;
  switch (work->kind) {
  case 0:
  case 1:
    data = H_Cdvd_ArchiveGetFile(archive, 4, &size);
    spriteSet = func_00112420(data);
    work->spriteB = spriteSet;
    break;
  case 3:
    data = H_Cdvd_ArchiveGetFile(archive, 4, &size);
    spriteSet = func_00112420(data);
    work->spriteB = spriteSet;
    break;
  case 2:
  case 4:
    data = H_Cdvd_ArchiveGetFile(archive, 4, &size);
    spriteSet = func_00112420(data);
    work->spriteC = spriteSet;
    break;
  }
  printf((char*)&gp0xffffaa08, DAT_006a3e18, 0x730);
  printf("psStatusSpriteInit 2\n");
  H_Dbprt_FmtLog("psStatusSpriteInit 2\n");
}
/* measured: 003CA230 nd 8 -> 0; retain the argument order of the typed archive logs. */
#pragma push
#pragma opt_propagation off
// FUN_003CA230
u32 FUN_003ca230(KwlnTask *task)
{
    FclMiscScreenWork *work = kwlnTaskGetWorkData(task);

    switch (work->state) {
    case 1:
        work->state = 2;
        printf((char *)&gp0xffffaa08, DAT_006a3e18, 0x73d);
        printf("psStatusCalc START\n");
        H_Dbprt_FmtLog("psStatusCalc START\n");
        /* fall through */
    case 2:
        work->state = 3;
        work->archive = H_Cdvd_Request(work->package, 1);
        printf((char *)&gp0xffffaa08, DAT_006a3e18, 0x741);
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
    case 3:
        if (H_Cdvd_IsFileLoaded(work->archive) != 0) {
            FUN_003c9fe0(work);
            work->state = 4;
            work->flags |= 0x20;
            printf((char *)&gp0xffffaa08, DAT_006a3e18, 0x747);
            printf("psStatusCalc LOAD_SYNC\n");
            H_Dbprt_FmtLog("psStatusCalc LOAD_SYNC\n");
        }
        break;
    case 4:
        if ((work->flags & 8) != 0) {
            work->flags |= 1;
            work->fadeFrame++;
            work->drawColor = work->fadeFrame * 255 / work->fadeInFrames;
            if (work->fadeFrame >= work->fadeInFrames) {
                work->fadeFrame = 0;
                work->flags &= ~8;
            }
        } else if ((work->flags & 0x10) != 0) {
            work->fadeFrame++;
            work->drawColor = 255 - work->fadeFrame * 255 / work->fadeOutFrames;
            if (work->fadeFrame >= work->fadeOutFrames) {
                work->fadeFrame = 0;
                work->flags &= ~0x10;
                work->flags &= ~1;
            }
        }
        if ((work->flags & 0x40) != 0) {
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
        if ((work->flags & 1) != 0) {
            if ((work->flags & 4) != 0) {
                FUN_00133b80(work->drawTask, 0, (work->statMode & ~0xff) | (u8)FUN_00133b70(work->drawTask));
                work->flags &= ~4;
            }
            FUN_00133b80(work->drawTask, work->preview.persona.id, (work->statMode & ~0xff) | (u8)FUN_00133b70(work->drawTask));
            FUN_00133b40(work->drawTask, (u8)work->drawColor);
        } else {
            FUN_00133b80(work->drawTask, 0, (work->statMode & ~0xff) | (u8)FUN_00133b70(work->drawTask));
        }
        break;
    }
    return 0;
}
#pragma opt_propagation reset
#pragma pop
// FUN_003CA610
u32 FUN_003ca610(KwlnTask* task)
{
    FclMiscMenuWork* work;

    work = kwlnTaskGetWorkData(task);
    if ((work->flags & 1) != 0 && work->paramA.active != 0) {
        work->callbackE0(work);
    }
    return 0;
}
// FUN_003CA660
u32 FUN_003ca660(KwlnTask* task)
{
    FclMiscMenuWork* work;

    work = kwlnTaskGetWorkData(task);
    if ((work->flags & 1) != 0 && work->paramA.active != 0) {
        work->callbackE4(work);
    }
    return 0;
}
// FUN_003CA6B0


void FUN_003ca6b0(void)
{
  FclMiscScreenWork* work;
  s32 resource;

  work = (FclMiscScreenWork*)FUN_00195540();
  resource = func_00119a60(6);
  func_001124b0((void*)resource);
  resource = func_00119a60(8);
  func_001124b0((void*)resource);
  resource = func_00119a60(10);
  func_001124b0((void*)resource);
  func_001124b0(work->spriteA);
  if (work->spriteB != 0) {
    func_001124b0(work->spriteB);
  }
  if (work->spriteC != 0) {
    func_001124b0(work->spriteC);
  }
  FUN_00100ec0((s32)work->archive);
  RwFree(work);
}

// FUN_003CA780
u32 FUN_003ca780(int x, int y, float depth, u32 rgba, u32 frame, s16 unk24, u16 unk26,
                 float unk20, float scaleX, float scaleY, MaestroBlobNode* spriteSet)
{
  MaestroRenderNode* sprite;

  sprite = campD8MakeSprite(NULL, spriteSet, frame);
  sprite->x = (float)x;
  sprite->y = (float)y;
  sprite->depth = depth;
  sprite->alphaLoss = 0xff - (rgba & 0xff);
  sprite->red = (char)(rgba >> 0x18);
  sprite->green = (char)(rgba >> 0x10);
  sprite->blue = (char)(rgba >> 8);
  sprite->pivotX = unk24;
  sprite->pivotY = unk26;
  sprite->angle = unk20;
  sprite->xScale = (u16)(4096.0f * scaleX);
  sprite->yScale = (u16)(4096.0f * scaleY);
  campD8SetSprite(sprite, 1);
  campD8SubmitSprite(sprite);
  return 0;
}
static inline void fclMiscClearStatusOrigin(void *origin)
{
    u8 *bytes = origin;
    s32 i = sizeof(CampVec2);
    if (bytes != NULL) {
        do {
            *bytes++ = 0;
            i--;
        } while (i != 0);
    }
}

// FUN_003CA960
void FUN_003ca960(FclMiscScreenWork *work)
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
        s32 fadeFrames = (s32)(gUnk_007cadd0 * length);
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
            fade = (s32)((f32)work->drawColor * (1.0f - weight));
            if ((work->flags & 2) != 0) {
                FUN_001332f0(position, 0.0f, preview, &preview->persona, fade);
            } else {
                FUN_00133180(position, 0.0f, preview, &preview->persona, fade);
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
            fade = (s32)((f32)work->drawColor * weight);
            if ((work->flags & 2) != 0) {
                FUN_001332f0(position, 0.0f, preview, &preview->persona, fade);
            } else {
                FUN_00133180(position, 0.0f, preview, &preview->persona, fade);
            }
        }
    } else {
        if ((flags & 2) != 0) {
            f32 depth = 0.0f;
            s16 fade = work->drawColor;
            FUN_001332f0(position, depth, selected, &selected->persona, fade);
        } else {
            f32 depth = 0.0f;
            s16 fade = work->drawColor;
            FUN_00133180(position, depth, selected, &selected->persona, fade);
        }
    }
}
/* measured: 003CACC0 nd 88 -> 0; the tab strip element addresses hoist out of the loop. */
#pragma push
#pragma opt_loop_invariants on
// FUN_003CACC0
void FUN_003cacc0(FclMiscScreenWork *work)
{
    s16 base[5] = {195, 177, 159, 141, 123};
    s16 step[5] = {84, 74, 66, 60, 56};
    s32 n;
    s32 i;
    s32 last;

    n = work->count - 3;
    for (i = 0; i < work->count - 1; i++) {
        if (work->index == i) {
            FUN_003ca780(base[n] + i * step[n], 0xa, 0.0f, work->drawColor | 0xffffff00, 0x18, 0, 0, 0.0f, 1.0f, 1.0f, work->spriteA);
            FUN_003ca780(base[n] + i * step[n], 8, 0.0f, work->drawColor | 0xffffff00, i * 2 + 0x1a, 0, 0, 0.0f, 1.0f, 1.0f, work->spriteA);
        } else {
            FUN_003ca780(base[n] + i * step[n], 0xa, 0.0f, work->drawColor | 0xffffff00, 0x17, 0, 0, 0.0f, 1.0f, 1.0f, work->spriteA);
            FUN_003ca780(base[n] + i * step[n], 8, 0.0f, work->drawColor | 0xffffff00, i * 2 + 0x19, 0, 0, 0.0f, 1.0f, 1.0f, work->spriteA);
        }
    }
    last = work->count - 1;
    if (work->index == last) {
        FUN_003ca780(base[n] + last * step[n], 0xa, 0.0f, work->drawColor | 0xffffff00, 0x18, 0, 0, 0.0f, 1.0f, 1.0f, work->spriteA);
        FUN_003ca780(base[n] + last * step[n], 8, 0.0f, work->drawColor | 0xffffff00, 0x26, 0, 0, 0.0f, 1.0f, 1.0f, work->spriteA);
        return;
    }
    FUN_003ca780(base[n] + last * step[n], 0xa, 0.0f, work->drawColor | 0xffffff00, 0x17, 0, 0, 0.0f, 1.0f, 1.0f, work->spriteA);
    FUN_003ca780(base[n] + last * step[n], 8, 0.0f, work->drawColor | 0xffffff00, 0x25, 0, 0, 0.0f, 1.0f, 1.0f, work->spriteA);
}
#pragma opt_loop_invariants reset
#pragma pop
// FUN_003CB050
void FUN_003cb050(s32 x, s32 y, f32 depth, u32 unusedColor, s32 align, s32 index, s32 line, s32 lineCount, void *userData)
{
    FclMiscScreenWork *work = userData;
    s32 offset;

    if (align == 0) {
        offset = y - line * 4;
        FUN_003ca780(x, offset, 0.0f, work->drawColor | -0x100, index + 2,
                     0, 0, 0.0f, 1.0f, 1.0f, work->spriteC);
    } else {
        offset = y + (lineCount - line) * 4;
        FUN_003ca780(x, offset, 0.0f, work->drawColor | -0x100, index + 2,
                     0, 0, 0.0f, 1.0f, 1.0f, work->spriteC);
    }
}
static inline void fclMiscDrawScreenFrame(FclMiscScreenWork* work)
{
    FUN_003ca780(0, 0, 0.0f, work->drawColor | -0x100, 2, 0, 0, 0.0f, 1.0f, 1.0f, work->spriteA);
    FUN_003ca780(-0x165, 0xbd, 0.0f, work->drawColor | -0x100, 0, 0, 0, -35.0f, 1.0f, 1.0f, work->spriteA);
    FUN_003ca780(-0x61, 0xbd, 0.0f, work->drawColor | -0x100, 1, -0x104, 0, -35.0f, 1.0f, 1.0f, work->spriteA);
}

// FUN_003CB100
void FUN_003cb100(FclMiscScreenWork* work)
{
    fclMiscDrawScreenFrame(work);
}

static inline void fclMiscDrawStatusKindLabels(FclMiscScreenWork *work)
{
    switch (work->kind) {
    case 0:
    case 1:
    case 3:
        FUN_003ca780(0x2a, 0xc, 0.0f, work->drawColor | -0x100, 2, 0, 0, 0.0f, 1.0f, 1.0f, work->spriteB);
        FUN_003ca780(0x207, 0xc, 0.0f, work->drawColor | -0x100, 3, 0, 0, 0.0f, 1.0f, 1.0f, work->spriteB);
        break;
    case 2:
    case 4:
        FUN_003ca780(0x16, 0xc, 0.0f, work->drawColor | -0x100, 0x15, 0, 0, 0.0f, 1.0f, 1.0f, work->spriteA);
        FUN_003ca780(0x21b, 0xc, 0.0f, work->drawColor | -0x100, 0x16, 0, 0, 0.0f, 1.0f, 1.0f, work->spriteA);
        break;
    }
}

typedef void (*FclMiscCampStatusDraw)(CampVec2 position, f32 alpha,
                                      const CampStatPreview *preview, DatPersonaWork *persona, s32 fade);

static inline void fclMiscDrawStatusBackdrop(FclMiscScreenWork *work)
{
    FUN_003ca780(0, 0x25, 0.0f, work->drawColor | -0x100, 5, 0, 0, 0.0f, 1.0f, 1.0f, work->spriteA);
    FUN_003ca780(0x16b, 0x25, 0.0f, work->drawColor | -0x100, 6, 0, 0, 0.0f, 1.0f, 1.0f, work->spriteA);
    FUN_003ca780(0, 0x62, 0.0f, work->drawColor | -0x100, 4, 0, 0, 0.0f, 1.0f, 1.0f, work->spriteA);
    FUN_003ca780(0, 0, 0.0f, work->drawColor | -0x100, 3, 0, 0, 0.0f, 1.0f, 1.0f, work->spriteA);
    FUN_00133a80(work->drawTask);
}

#define FCL_MISC_DRAW_STATUS_PREVIEW(work, draw, position) \
    do { \
        fclMiscClearStatusOrigin(&(position)); \
        if ((work->flags & 2) != 0) { \
            f32 depth = 0.0f; \
            s16 fade = work->drawColor; \
            FUN_001332f0(position, depth, &work->preview, &work->preview.persona, fade); \
        } else { \
            f32 depth = 0.0f; \
            s16 fade = work->drawColor; \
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
        FUN_003ca780(0xaa, 8, 0.0f, work->drawColor | -0x100, 0, 0, 0, 0.0f, 1.0f, 1.0f, work->spriteB);
        FUN_003ca780(0x178, 8, 0.0f, work->drawColor | -0x100, 1, 0, 0, 0.0f, 1.0f, 1.0f, work->spriteB);
    }
}

static inline void fclMiscDrawSocialLinkBonus(FclMiscScreenWork *work)
{
    char text[8];
    u16 personaId = work->preview.persona.id;
    if (personaId != 0 && work->preview.bonusExperience != 0) {
        s16 rank = datGetSocialLinkLevel(func_0016deb0(gPersonaTable[personaId].arcana));
        FUN_003ca780(0x169, 0xc9, 0.0f, work->drawColor | -0x100, 0, 0, 0, 0.0f, 1.0f, 1.0f, work->spriteC);
        sprintf(text, sFclStatusRankFormat, rank);
        FUN_0040ec50(0x20e, 0xc7, 0.0f, work->drawColor | -0x100, 0, text, 0, 0x17, FUN_003cb050, work);
        sprintf(text, sFclStatusBonusFormat, work->preview.bonusExperience);
        FUN_0040ec50(0x264, 0xfc, 0.0f, work->drawColor | -0x100, 1, text, 1, 0x1b, FUN_003cb050, work);
    }
}

// FUN_003CB1F0
void FUN_003cb1f0(FclMiscScreenWork *work)
{
    fclMiscDrawStatusBody(work, FUN_00133180);
    switch (work->labelMode) {
    case 0:
        FUN_003ca780(0xc1, 8, 0.0f, work->drawColor | -0x100, 0x14, 0, 0, 0.0f, 1.0f, 1.0f, work->spriteA);
        fclMiscDrawSocialLinkBonus(work);
        break;
    case 1:
        fclMiscDrawStatusKindLabels(work);
        FUN_003ca780(0xc1, 8, 0.0f, work->drawColor | -0x100, 0x14, 0, 0, 0.0f, 1.0f, 1.0f, work->spriteA);
        break;
    case 2:
        fclMiscDrawStatusKindLabels(work);
        FUN_003cacc0(work);
        fclMiscDrawSocialLinkBonus(work);
        break;
    }
}
// FUN_003CB960
void FUN_003cb960(FclMiscScreenWork* work)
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
                FUN_003ca780(x, 10, 0.0f, work->drawColor | -0x100, activeLeft, 0, 0, 0.0f, 1.0f, 1.0f, work->spriteA); \
                FUN_003ca780(entry[2], 10, 0.0f, work->drawColor | -0x100, activeRight, 0, 0, 0.0f, 1.0f, 1.0f, work->spriteA); \
                FUN_003ca780(x, 10, 0.0f, work->drawColor | -0x100, labelIndex + activeText, 0, 0, 0.0f, 1.0f, 1.0f, work->spriteA); \
            } else { \
                s32 labelIndex = i * 2; \
                s16 *entry = &positions[i]; \
                s16 x = entry[0]; \
                FUN_003ca780(x, 10, 0.0f, work->drawColor | -0x100, idleLeft, 0, 0, 0.0f, 1.0f, 1.0f, work->spriteA); \
                FUN_003ca780(entry[2], 10, 0.0f, work->drawColor | -0x100, idleRight, 0, 0, 0.0f, 1.0f, 1.0f, work->spriteA); \
                FUN_003ca780(x, 10, 0.0f, work->drawColor | -0x100, labelIndex + idleText, 0, 0, 0.0f, 1.0f, 1.0f, work->spriteA); \
            } \
        } \
    } while (0)

#pragma push
// measured: FUN_003cba50 nd 64 -> 0; stage the tab positions before filling
// the arrays, without holding a shared sprite scale across calls.
#pragma opt_propagation off
#pragma opt_pulloutconstants off
// FUN_003CBA50
void FUN_003cba50(FclMiscScreenWork *work)
{
    CampVec2 position;

    switch (work->labelMode) {
    case 3:
        if (work->index == 1) {
            fclMiscDrawStatusBackdrop(work);
            FCL_MISC_DRAW_STATUS_PREVIEW(work, FUN_00133180, position);
            fclMiscDrawStatusKindLabels(work);
            FCL_DRAW_STATUS_TABS(sFclStatusPreviewTabX, 0x33, 0x35, 0x37,
                                 0x32, 0x34, 0x36);
        } else {
            FUN_003ca780(0, 0, 0.0f, work->drawColor | -0x100, 3, 0, 0, 0.0f, 1.0f, 1.0f, work->spriteA);
            fclMiscDrawStatusKindLabels(work);
            FCL_DRAW_STATUS_TABS(sFclStatusPreviewTabX, 0x33, 0x35, 0x37,
                                 0x32, 0x34, 0x36);
        }
        break;
    case 4:
        /* Retail draws the comparison panel on both paths (003CC2F8–003CCBFC). */
        if (work->index == 1) {
            fclMiscDrawStatusBackdrop(work);
            FUN_003ca960(work);
            fclMiscDrawStatusKindLabels(work);
            FCL_DRAW_STATUS_TABS(sFclStatusCompareTabX, 0x45, 0x34, 0x47,
                                 0x46, 0x35, 0x48);
        } else {
            fclMiscDrawStatusBackdrop(work);
            FUN_003ca960(work);
            fclMiscDrawStatusKindLabels(work);
            FCL_DRAW_STATUS_TABS(sFclStatusCompareTabX, 0x45, 0x34, 0x47,
                                 0x46, 0x35, 0x48);
        }
        break;
    default:
        FUN_003ca780(0xc1, 8, 0.0f, work->drawColor | -0x100, 0x14, 0, 0, 0.0f, 1.0f, 1.0f, work->spriteA);
        break;
    }
}
#pragma pop
#pragma opt_propagation reset
#pragma opt_pulloutconstants reset

#undef FCL_DRAW_STATUS_TABS
#undef FCL_MISC_DRAW_STATUS_PREVIEW

// FUN_003CCC30
void FUN_003ccc30(void)
{
}

// FUN_003CCC40
void FUN_003ccc40(FclMiscScreenWork *work)
{
    fclMiscDrawScreenFrame(work);
    fclMiscDrawStatusBody(work, FUN_00133460);
    fclMiscDrawStatusDecorations(work);
    if (work->labelMode == 1) {
        fclMiscDrawStatusKindLabels(work);
    }
}
// Retail sibling at 0x3cd0a0: standalone jr $ra nullsub.
// FUN_003CD0A0
void FUN_003cd0a0(void)
{
}

// FUN_003CD0B0
void FUN_003cd0b0(FclMiscScreenWork *work)
{
    fclMiscDrawScreenFrame(work);
    fclMiscDrawStatusBody(work, FUN_00133180);
    fclMiscDrawStatusDecorations(work);
    if (work->labelMode == 1) {
        fclMiscDrawStatusKindLabels(work);
    }
    if (work->spriteB != 0) {
        FUN_003ca780(0x1d4, 0x1a1, 0.0f, work->drawColor | -0x100, 0xd, 0, 0, 0.0f, 1.0f, 1.0f, work->spriteB);
        FUN_003ca780(0x231, 0x1a1, 0.0f, work->drawColor | -0x100, 0xe, 0, 0, 0.0f, 1.0f, 1.0f, work->spriteB);
    }
}
// Retail sibling at 0x3cd590: standalone jr $ra nullsub.
// FUN_003CD590
void FUN_003cd590(void)
{
}
// FUN_003CD5A0
void FUN_003cd5a0(FclMiscScreenWork *work)
{
    fclMiscDrawScreenFrame(work);
    fclMiscDrawStatusBody(work, FUN_00133180);
    fclMiscDrawStatusDecorations(work);
    if (work->labelMode == 1) {
        fclMiscDrawStatusKindLabels(work);
    }
}
// FUN_003CDA00


u32 FUN_003cda00(void)
{
  u32 context;

  context = FUN_00195540();
  if (mdlStreamRead(context) != 0) {
    mdlDestroy(context);
    return 0xffffffff;
  }
  return 0;
}
// W447 argument-materialisation ordering: scoped handle/firstArg locals preserve retail's lhu, zero, pointer setup for both calls.

#pragma push
/* W389 sweep: opt_propagation off measured nd20/obj320 -> nd12/obj320 (window 320). */
#pragma opt_propagation off
// FUN_003CDA60
KwlnTask* FUN_003cda60(KwlnTask* parent, s32 unused)
{
  FclMiscEffectWork* work;
  RwV3d rotation = {0.0f, 0.0f, 500.0f};
  RwV3d translation = {0.0f, 1.0f, 0.0f};
  FclMiscRGBA color = {255, 255, 255, 255};

  work = (FclMiscEffectWork*)RwMalloc(0x100, 0x40000);
  memset(work,0,0x100);
  work->effectId = 0;
  work->state = 1;
  FUN_004c31b0(180.0f,&work->matrix40,&translation,0);
  FUN_004c35d0(&work->matrix40,&rotation,2);
  work->color = color;
  FUN_0016bc80(0,work->effectId,&work->ambientColor);
  FUN_0016bdb0(0,work->effectId,&work->directionalColor);
  return FUN_00194b20(parent,"psModel",0x147c,
                FUN_003ce2a0,FUN_003cf080,work);
}
#pragma opt_propagation reset
#pragma pop
// FUN_003CDBA0
u32 func_003cdba0(KwlnTask* task, u16 effectId)
{
    u32 result;
    FclMiscEffectWork* work;
    u32 flags;

    work = kwlnTaskGetWorkData(task);
    if (work == NULL) {
        K_Assert(DAT_006a3e18, 0x9e2);
    }
    if (work->effectId == effectId) {
        work->pendingId = 0;
        result = 0;
    } else {
        flags = work->flags;
        if ((flags & 1) == 0) {
            work->pendingId = effectId;
            result = 0;
        } else {
            if (effectId != 0) {
                flags &= 0xfffffffe;
                work->flags = flags;
                work->state = 2;
            } else {
                if (work->handle != 0) {
                    mdlDestroy(work->handle);
                    work->handle = 0;
                }
            }
            work->effectId = effectId;
            work->pendingId = 0;
            result = 1;
        }
    }
    return result;
}

// FUN_003CDC80
u32 func_003cdc80(KwlnTask* task)
{
    FclMiscEffectWork* work;

    work = kwlnTaskGetWorkData(task);
    if (work == NULL) {
        K_Assert(DAT_006a3e18, 0xa01);
    }
    return work->flags & 1;
}
// FUN_003CDCD0
u32 FUN_003cdcd0(KwlnTask* task, u32 arg1, u32 arg2, u32 arg3)
{
    FclMiscEffectWork* work;
    u32 result;
    extern u32 FUN_003182d0(u32, u32, u32, u32, u32);

    work = kwlnTaskGetWorkData(task);
    if (work == NULL) {
        K_Assert(DAT_006a3e18, 0xa08);
    }
    if ((work->flags & 1) == 0) {
        result = 0;
    } else {
        result = FUN_003182d0(work->handle, 0, arg1, arg2, arg3);
    }
    return result;
}
// FUN_003CDD80
u8 FUN_003cdd80(KwlnTask* task)
{
    u8 result;
    FclMiscEffectWork* work;

    work = kwlnTaskGetWorkData(task);
    if (work == NULL) {
        K_Assert(DAT_006a3e18, 0xa10);
    }
    if ((work->flags & 1) == 0) {
        result = 1;
    } else {
        result = ((FclMiscEffect*)work->handle)->state == 1;
    }
    return result;
}
// FUN_003CDE00
void FUN_003cde00(KwlnTask* task, s32 flags)
{
    FclMiscEffectWork* work;

    work = kwlnTaskGetWorkData(task);
    if (work == NULL) {
        K_Assert(DAT_006a3e18, 0xa18);
    }
    work->flags |= flags << 0x10;
}
// FUN_003CDE70
void FUN_003cde70(KwlnTask* task, s32 flags)
{
    FclMiscEffectWork* work;

    work = kwlnTaskGetWorkData(task);
    if (work == NULL) {
        K_Assert(DAT_006a3e18, 0xa1e);
    }
    work->flags &= ~(flags << 0x10);
}
// FUN_003CDEE0
void FUN_003cdee0(KwlnTask* task, u16 value)
{
    FclMiscEffectWork* work;

    work = kwlnTaskGetWorkData(task);
    if (work == NULL) {
        K_Assert(DAT_006a3e18, 0xa26);
    }
    work->group = value;
}
// FUN_003CDF40
void FUN_003cdf40(KwlnTask* task, FclMiscRGBA* value, s32 mode)
{
    FclMiscEffectWork* work;

    work = kwlnTaskGetWorkData(task);
    if (work == NULL) {
        K_Assert(DAT_006a3e18, 0xa51);
    }
    if (mode == 0) {
        work->colorFade.start = *value;
        work->colorFade.target = work->colorFade.start;
        work->color = work->colorFade.target;
    } else {
        work->colorFade.target = *value;
        work->colorFade.start = work->color;
    }
    work->colorFade.elapsed = 0;
    work->colorFade.duration = mode;
}
// FUN_003CE060
void FUN_003ce060(KwlnTask* task, RwRGBAReal* value, s32 mode)
{
    FclMiscEffectWork* work;

    work = kwlnTaskGetWorkData(task);
    if (work == NULL) {
        K_Assert(DAT_006a3e18, 0xa61);
    }
    if (mode == 0) {
        work->ambientFade.start = *value;
        work->ambientFade.target = work->ambientFade.start;
        work->ambientColor = work->ambientFade.target;
    } else {
        work->ambientFade.target = *value;
        work->ambientFade.start = work->ambientColor;
    }
    work->ambientFade.elapsed = 0;
    work->ambientFade.duration = mode;
}
// FUN_003CE180
void FUN_003ce180(KwlnTask* task, RwRGBAReal* value, s32 mode)
{
    FclMiscEffectWork* work;

    work = kwlnTaskGetWorkData(task);
    if (work == NULL) {
        K_Assert(DAT_006a3e18, 0xa77);
    }
    if (mode == 0) {
        work->directionalFade.start = *value;
        work->directionalFade.target = work->directionalFade.start;
        work->directionalColor = work->directionalFade.target;
    } else {
        work->directionalFade.target = *value;
        work->directionalFade.start = work->directionalColor;
    }
    work->directionalFade.elapsed = 0;
    work->directionalFade.duration = mode;
}












extern u32 mdlCreateAndResolvePath(s32 type, s32 id, s32 mode);
extern void mdl00319050(u32 mdl);
extern void mdl00319070(u32 mdl);
extern void func_00319230(u32 mdl, s32 mode);
extern u32 FUN_0017c0e0(u32 id);
// FUN_003CE2A0
s32 FUN_003ce2a0(KwlnTask *task)
{
    FclMiscEffectWork *work = kwlnTaskGetWorkData(task);
    u8 scratch[8] = {0}; /* retail zero-fills an 8-byte local here; nothing reads it */
    FclMiscColorFade *colorFade;
    FclMiscLightFade *ambientFade;
    FclMiscLightFade *directionalFade;

    switch (work->state) {
    case 1:
        work->state = 2;
    case 2:
        if (work->handle != 0) {
            mdlDestroy(work->handle);
        }
        if (work->effectId == 0) {
            work->state = 4;
            work->flags |= 1;
        } else {
            work->handle = mdlCreateAndResolvePath(0xb, (u16)work->effectId, 0);
            work->state = 3;
    case 3:
            if (mdlStreamRead(work->handle) != 0) {
                func_00319230(work->handle, 8);
                work->state = 4;
                work->flags |= 1;
                if (work->pendingId != 0) {
                    func_003cdba0(task, work->pendingId);
                } else {
                    ((FclMiscEffect *)work->handle)->flags &= 0xfeff;
                    mdl00319050(work->handle);
                    switch ((u16)FUN_0017c0e0(work->effectId)) {
                    case 2:
                        ((FclMiscEffect *)work->handle)->flags |= 0x200;
                        break;
                    case 4:
                        mdl00319070(work->handle);
                        break;
                    case 8:
                        break;
                    }
                    FUN_0016bc80(0, (u16)work->effectId, &work->ambientColor);
                    FUN_0016bdb0(0, (u16)work->effectId, &work->directionalColor);
                }
            }
        }
        break;
    case 4:
        if ((work->flags & 1) && (work->flags & 0x10000)) {
            colorFade = &work->colorFade;
            if (work->colorFade.elapsed < work->colorFade.duration) {
                colorFade->elapsed = work->colorFade.elapsed + 1;
                work->color.red = colorFade->start.red + (f32)(colorFade->elapsed * (colorFade->target.red - colorFade->start.red)) / (f32)colorFade->duration;
                work->color.green = colorFade->start.green + (f32)(colorFade->elapsed * (colorFade->target.green - colorFade->start.green)) / (f32)colorFade->duration;
                work->color.blue = colorFade->start.blue + (f32)(colorFade->elapsed * (colorFade->target.blue - colorFade->start.blue)) / (f32)colorFade->duration;
                work->color.alpha = colorFade->start.alpha + (f32)(colorFade->elapsed * (colorFade->target.alpha - colorFade->start.alpha)) / (f32)colorFade->duration;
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
            FUN_003cea50(work);
        }
        break;
    }
    return 0;
}
extern RwCamera* RwCameraSetViewOffset(RwCamera* camera, const RwV2d* offset);
#include "Main/campDataBridge.h"
#include "libc.h"
extern void func_00317a20(u32 mdl);
extern void mdl00318a70(u32 mdl, RwMatrix* matrix, RwOpCombineType combineOp);
extern void mdlScale(u32 mdl, const RwV3d* scale, RwOpCombineType combineOp);
extern void mdlSetColor(u32 mdl, const FclMiscRGBA* color);
// FUN_003CEA50
s32 FUN_003cea50(FclMiscEffectWork *work)
{
    FclMiscRGBA color;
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
    quat = DAT_006a4240;
    axis = sFclMiscAssistAxis;
    {
        RwV3d offset = {0};
        RwV3d scale = sFclMiscUnitScale;

        frameMatrix = &((RwFrame *)kwlnGetMainCamera()->object.object.parent)->modelling;
        K_View_SetFov(kwlnGetMainCamera(), 40.0f);
        RpLightSetColor(kwlnGetAmbientLight(), &work->ambientColor);
        RpLightSetColor(kwlnGetDirectionalLight(), &work->directionalColor);
        FUN_0016bee0(0, work->effectId, &quat);
        RtQuatConvertToMatrix(&quat, &lightMatrix);
        RwMatrixMultiply(&lightMatrix, &lightMatrix, frameMatrix);
        RwFrameTransform((RwFrame *)kwlnGetDirectionalLight()->object.object.parent, &lightMatrix, rwCOMBINEREPLACE);
        kwlnGetDirectionalLight()->object.object.flags = 3;
        kwlnGetDirectionalLight();
        RpWorldRemoveLight(kwlnGetWorld(gCurrWorldIdx), func_00198580());
        FUN_0016bf80(work->group, work->effectId, &record);
        viewOffset.x = (f32)record.viewWidth / 640.0f;
        viewOffset.y = (f32)record.viewHeight / 448.0f;
        offset.x = (f32)(work->offset[0] + record.offset[0]);
        offset.y = (f32)(work->offset[1] + record.offset[1]);
        offset.z = (f32)(work->offset[2] + record.offset[2]);
        scale.x = scale.y = scale.z = work->scale + record.scale; /* retail stores z, y, x from one sum: the chain */
        memcpy(&color, &work->color, 4);
        color.alpha = color.alpha * record.opacity / 255;
        modelMatrix = work->matrix40;
        RwMatrixRotate(&modelMatrix, &axis, record.angle, rwCOMBINEPRECONCAT);
        RwMatrixTranslate(&modelMatrix, &offset, rwCOMBINEPOSTCONCAT);
        RwMatrixMultiply(&modelMatrix, &modelMatrix, frameMatrix);
        mdl00318a70(work->handle, &modelMatrix, rwCOMBINEREPLACE);
        mdlScale(work->handle, &scale, rwCOMBINEPRECONCAT);
        mdlSetColor(work->handle, &color);
        RwCameraSetViewOffset(kwlnGetMainCamera(), &viewOffset);
        if (RwCameraBeginUpdate(kwlnGetMainCamera()) != NULL) {
            RwRenderStateSet(6, 1);
            RwRenderStateSet(8, 1);
            RwRenderStateSet(0xe, 0);
            RpSkyRenderStateSet(2, (void *)0x44);
            RpSkyRenderStateSet(3, (void *)0x717fb);
            func_00317a20(work->handle);
            RwCameraEndUpdate(kwlnGetMainCamera());
        } else {
            K_Assert(DAT_006a3e18, 0xb2d);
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
void fclCombine003cf080(void)
{
    FclBankTaskWork* work;

    work = (FclBankTaskWork*)FUN_00195540();
    if (work->child != 0) {
        if (mdlStreamRead(work->child) != 0) {
            mdlDestroy(work->child);
        } else {
            FUN_00194b20(0, "psModel_dummy", 0x147c, FUN_003cda00, 0, work->child);
        }
    }
    RwFree(work);
}

// FUN_003cf120
s32 fclCombine003cf120(void)
{
    gFclBankManager = (FclBankManager*)FUN_003c44d0(0x40, 0, 0, 0);
    return (s32)gFclBankManager->table;
}

/* measured: 003cf160 nd 26 -> 0 with peephole off */
#pragma push
#pragma peephole off
// FUN_003CF160
s16 fclCombine003cf160(s32 id, s32 mask)
{
    u32 lo;
    u32 mid;
    u32 hi;

    printf(gFclBankAssertFormat, "fclBankManager.c", 0x66);
    lo = (u32)id & 0xff;
    mid = ((u32)id & 0xff00) >> 8;
    hi = ((u32)id & 0xffff0000) >> 0x10;
    printf((char*)"%x:%d:%d:%d\n", id, hi, mid, lo);
    H_Dbprt_FmtLog("%x:%d:%d:%d\n", id, hi, mid, lo);
    return FUN_003cf960(id, mask) != NULL;
}
#pragma pop
#pragma peephole reset

#pragma push
#pragma opt_propagation off
// FUN_003cf240
s32 fclCombine003cf240(s32 id, s32 mask)
{
    FclBankTable* table;
    s16 index;
    s16 flagMask;
    u32 lo;
    u32 mid;
    u32 hi;

    printf(gFclBankAssertFormat, "fclBankManager.c", 0x7e);
    lo = (u32)id & 0xff;
    mid = ((u32)id & 0xff00) >> 8;
    hi = ((u32)id & 0xffff0000) >> 0x10;
    printf((char*)"%d:%d:%d:%d\n", id, hi, mid, lo);
    H_Dbprt_FmtLog("%d:%d:%d:%d\n", id, hi, mid, lo);
    index = fclCombine003cf8f0(id);
    if (index != -1) {
        table = gFclBankManager->table;
        flagMask = mask & 0xff00;
        table->slots[index].flags |= flagMask;
        printf(gFclBankAssertFormat, "fclBankManager.c", 0x83);
        printf((char*)"fclBankManagerSetState:Bank Hit[%d]!!!\n", index);
        H_Dbprt_FmtLog("fclBankManagerSetState:Bank Hit[%d]!!!\n", index);
        return 1;
    }
    return 0;
}
#pragma pop

// FUN_003cf3a0
s32 fclCombine003cf3a0(s32 wantAlt)
{
    FclBankSlot* slot;
    s32 i;
    s16 flags;

    slot = gFclBankManager->table->slots;
    i = 0;
    while (i < 3) {
        flags = slot->flags;
        if ((flags & 1) != 0 && (flags & 8) != 0) {
            if (wantAlt != 0 && (flags & 0x100) != 0) {
                return slot->info;
            }
            if (wantAlt == 0 && (flags & 0x100) == 0) {
                return slot->info;
            }
        }
        slot++;
        i++;
    }
    return 0;
}

// FUN_003cf440
void fclCombine003cf440(void)
{
    s16 flags;
    s32 i;
    FclBankNode* next;
    FclBankNode* node;
    FclBankSlot* slot;

    slot = gFclBankManager->table->slots;
    for (i = 0; i < 3; i++) {
        flags = slot->flags;
        if ((flags & 1) != 0) {
            if ((flags & 8) != 0 || (flags & 2) != 0) {
                slot->flags |= 0x400;
            }
            if (datGetFlag(0x1419) == 0) {
                slot->flags |= 0x800;
            }
        }
        slot++;
    }
    node = gFclBankManager->nodes;
    while (node != 0) {
        next = node->next;
        comuDataRemoveAndReleaseNode((NmContext*)gFclBankManager, (NmList*)&gFclBankManager->nodes, (NmNode*)node);
        node = next;
    }
}

// FUN_003cf520
void fclCombine003cf520(void)
{
    s32 i;
    FclBankSlot* slot;
    s16 flags;

    slot = gFclBankManager->table->slots;
    for (i = 0; i < 3; i++) {
        flags = slot->flags;
        if ((flags & 1) != 0) {
            if ((flags & 8) != 0 || (flags & 2) != 0) {
                slot->flags |= 0x400;
            }
            if (datGetFlag(0x1419) == 0) {
                slot->flags |= 0x800;
            }
        }
        slot++;
    }
}

// FUN_003cf5d0
void fclCombine003cf5d0(void)
{
    s32 i;
    FclBankSlot* slot;
    s16 flags;

    slot = gFclBankManager->table->slots;
    for (i = 0; i < 3; i++) {
        flags = slot->flags;
        if ((flags & 1) != 0 && (flags & 8) == 0) {
            slot->flags = flags | 0x800;
        }
        slot++;
    }
}

// FUN_003cf630
s32 fclCombine003cf630(void)
{
    s32 i;
    FclBankSlot* slot;
    s16 flags;

    slot = gFclBankManager->table->slots;
    if (gFclBankManager->nodes != 0) {
        return 1;
    }
    for (i = 0; i < 3; i++) {
        flags = slot->flags;
        if ((flags & 1) != 0 && ((flags & 2) != 0 || (flags & 0x10) != 0)) {
            return 1;
        }
        slot++;
    }
    return 0;
}
static inline s16 fclBankFindUnusedSlot(FclBankTable *table)
{
    s32 i;
    FclBankSlot *slot = table->slots;
    for (i = 0; i < 3; i++) {
        if ((slot->flags & 1) == 0) {
            return i;
        }
        slot++;
    }
    return -1;
}

static inline s16 fclBankFindEvictableSlot(FclBankTable *table)
{
    s32 i;
    FclBankSlot *slot = table->slots;
    for (i = 0; i < 3; i++) {
        s16 flags = slot->flags;
        if ((flags & 1) != 0 && (flags & 2) == 0 && (flags & 8) == 0) {
            return i;
        }
        slot++;
    }
    return -1;
}

/* measured: 003CF6C0 nd 87 -> 0; keep the packed portrait fields staged before the index. */
#pragma push
#pragma opt_propagation off
// FUN_003CF6C0
s16 FUN_003cf6c0(FclBankNode *node)
{
    FclBankTable *table = gFclBankManager->table;
    FclBankSlot *slot;
    FclBankSlot *request;
    s16 index;

    index = fclBankFindUnusedSlot(table);
    if (index == -1) {
        index = fclBankFindEvictableSlot(table);
    }
    printf(gFclBankAssertFormat, "fclBankManager.c", 0x167);
    printf(sBankNoFmt, index);
    H_Dbprt_FmtLog(sBankNoFmt, index);
    if (index == -1) {
        return -1;
    }
    table = gFclBankManager->table;
    request = node->item;
    slot = &table->slots[index];
    slot->info = request->info;
    slot->flags = request->flags;
    slot->id = index;
    {
        u32 info = slot->info;
        s16 owner = (info & 0xffff0000) >> 16;
        s16 layer = (info & 0xff00) >> 8;
        s16 variant = info & 0xff;
        s16 portraitIndex = slot->id;
        func_00106860(portraitIndex, owner, layer, variant);
    }
    func_00106ec0(slot->id, 1);
    func_00106f30(slot->id, 0);
    slot->flags |= 1;
    slot->flags |= 2;
    comuDataRemoveAndReleaseNode((NmContext *)gFclBankManager, (NmList *)&gFclBankManager->nodes, (NmNode *)node);
    return index;
}
#pragma opt_propagation reset
#pragma pop

static inline s16 fclBankFindSlot(FclBankTable* table, s32 id)
{
    s32 i;
    FclBankSlot* entry = table->slots;

    for (i = 0; i < 3; i++) {
        if ((entry->flags & 1) != 0 && entry->info == id) {
            return (s16)i;
        }
        entry++;
    }
    return -1;
}

// FUN_003cf8f0
s16 fclCombine003cf8f0(s32 id)
{
    return fclBankFindSlot(gFclBankManager->table, id);
}
// FUN_003CF960
FclBankNode* FUN_003cf960(s32 id, s32 mask)
{
    FclBankTable* table = gFclBankManager->table;
    s16 index = fclBankFindSlot(table, id);

    if (index != -1) {
        s16 flags;
        flags = (u8)table->slots[index].flags;
        table->slots[index].flags = flags;
        table->slots[index].flags |= (s16)(mask & 0xff00);
        printf(gFclBankAssertFormat, "fclBankManager.c", 0x1b6);
        printf((char*)"fclBankManagerRequest:Bank Hit[%d]!!!\n", index);
        H_Dbprt_FmtLog("fclBankManagerRequest:Bank Hit[%d]!!!\n", index);
        return NULL;
    } else {
        FclBankNode* node = (FclBankNode*)FUN_003c4910((NmContext*)gFclBankManager, 0, sizeof(FclBankSlot));
        FclBankSlot* slot = node->item;
        s16 incoming = mask;
        slot->info = id;
        slot->flags = (incoming & 0xff00) | 3;
        return node;
    }
}
// FUN_003cfac0
s32 fclCombine003cfac0(FclBankSlot* target)
{
    FclBankSlot* slot;
    s32 result;
    s32 i;
    s16 flags;

    result = 1;
    slot = gFclBankManager->table->slots;
    for (i = 0; i < 3; i++) {
        if (slot != target) {
            flags = slot->flags;
            if ((flags & 1) != 0 && (flags & 8) != 0 && (flags & 0x100) == (target->flags & 0x100)) {
                slot->flags = flags | 0x400;
                if ((slot->flags & 4) == 0) {
                    result = 0;
                }
            }
        }
        slot++;
    }
    return result;
}
// FUN_003CFB50
void FUN_003cfb50(void)
{
    FclBankSlot *slot = gFclBankManager->table->slots;
    s32 i;

    for (i = 0; i < 3; i++) {
        if ((slot->flags & 1) != 0) {
            u16 state = slot->state;
            switch (state) {
            case 0:
                break;
            case 1:
                slot->state = 2;
                slot->flags |= 8;
                slot->flags |= 0x10;
                slot->flags &= ~4;
                slot->fadeFrame = 0;
                /* fall through */
            case 2: {
                s16 flags;
                s32 x;

                ++slot->fadeFrame;
                flags = slot->flags;
                if ((flags & 0x20) != 0) {
                    if ((flags & 0x100) != 0) {
                        x = -126;
                    } else {
                        x = 256;
                    }
                } else if ((flags & 0x100) != 0) {
                    x = slot->fadeFrame * 32 / 5 - 158;
                } else {
                    x = 288 - slot->fadeFrame * 32 / 5;
                }
                {
                    RwV2d position = {(f32)x};
                    func_00106fb0(slot->id, position);
                }
                func_00106e90(slot->id, slot->fadeFrame * 255 / 5);
                func_00106f60(slot->id, 0);
                if (slot->fadeFrame >= 5) {
                    slot->fadeFrame = 0;
                    slot->flags |= 4;
                    slot->flags &= ~0x10;
                    slot->state = 3;
                }
                break;
            }
            case 3:
                func_00106f60(slot->id, 0);
                break;
            case 4:
                slot->state = 5;
                slot->flags |= 0x10;
                slot->flags &= ~4;
                slot->fadeFrame = 0;
                /* fall through */
            case 5: {
                s16 frame = ++slot->fadeFrame;
                func_00106e90(slot->id, 255 - frame * 255 / 5);
                func_00106f60(slot->id, 0);
                if (slot->fadeFrame >= 5) {
                    slot->fadeFrame = 0;
                    slot->flags &= ~8;
                    slot->flags |= 4;
                    slot->flags &= ~0x10;
                    slot->state = 0;
                }
                break;
            }
            }
        }
        slot++;
    }
}



extern void (*PTR_LAB_007bb510[])();
extern f32 cosf(f32);


extern void H_Dbprt_FmtLog(const char* fmt, ...);
/* FUSION_PROTOS */









void* FUN_003c5470(NmNode* node);
void* FUN_003c5460();

void FUN_003c6f50(NmContext* ctx);

u32 LAB_003c5170[];

s32 datGetFlag(s32 param_1);
s32 FUN_003c5180(s32 param_1, s32 param_2);
u32 FUN_003c5490(NmContext* ctx);

void FUN_003c77a0(void);
NmNode* FUN_003c5240(NmContext* ctx, u32 id, const NmNodeDesc* desc, u16 argA, u16 argB);
void** FUN_003c5480(NmNode* node);
u32 FUN_003c6c50(NmContext* ctx);
NmNode* FUN_003c4e60(NmContext* ctx, NmList* list);
u32 FUN_003c4de0(NmContext* ctx, NmList* list, NmNode* cursor);
void FUN_003c6f50(NmContext* ctx);












void fclCombine003d3760(s32 param_1, s32 param_2, s32 param_3);







/* Removing this loses fclCombine003d03c0 (MATCH nd0 -> MISMATCH nd19) - measured W161. */


































// HARVESTED 3D-42FF


                                                  /* size = 0x2E70 */
