#include "itfMesFrameDraw.h"
#include "h_cdvd.h"
#include "h_maestro.h"
#include "Kosaka/k_assert.h"
#include "temporary.h"
#include "include_asm.h"
#include "rw/rwplcore.h"
#include "Kernel/Kwln/kwln.h"
#include "nmCmdList.h"
#include "fmGslCont.h"
#include "itfMesFrame.h"
#include "frTagTable.h"
#include "Event/Fcl/fclMiscTypes.h"
#include "Event/Fcl/fclCombineTypes.h"
#include "fr_font_internal.h"
#include "itfMesManager.h"
#include "Event/Fcl/fclPublic.h"
typedef u32 undefined3;
typedef u32 int3;
/* Pool node: doubly linked, with its slot index in the low byte of the third word. */
typedef struct FmGslContNode FmGslContNode;

/* Links precede the payload returned by fmGslContPopNode. */
typedef struct FmGslContLinks
{
    FmGslContNode* previous;  // 0x00
    FmGslContNode* next;      // 0x04
} FmGslContLinks;

typedef char FmGslContLinksSize[(sizeof(FmGslContLinks) == 8) ? 1 : -1];

struct FmGslContNode
{
    union {
        FmGslContLinks links;
        struct {
            FmGslContNode* previous;
            FmGslContNode* next;
        };
    };
    s32 index;               // 0x08. Sign-extended byte slot index
};

#define CONCAT13(a,b) ((((u32)(a) & 0xffu) << 24) | ((u32)(b) & 0x00ffffffu))

extern u32 DAT_007ce650;
extern RwIm2DVertex DAT_0095aec0[4];
extern u8 DAT_007cd52c;
extern u8 DAT_006a2a28[];
extern u8 DAT_006a2a2c[];
extern u8 DAT_006a2a30[];

#ifndef CONCAT44
#define CONCAT44(hi,lo) ((((u64)(hi)) << 32) | (u32)(lo))
#endif

typedef struct GslCacheState
{
    GslListNode* nodes;
    u8* storage;
    s32 width;
    s32 height;
    s32 halfArea;
    u32 capacity;
    u32 available;
    GslListNode* head;
} GslCacheState;

extern GslCacheState sFmGslCache;

/* The allocation address is saved immediately before the first node. */
typedef struct GslPoolAllocation
{
    struct GslPoolAllocation* allocation;
} GslPoolAllocation;

/* Region call-cast macros */


extern s8 sFmGslCacheInitialized;

/* Measured: FUN_003b41a0 nd 182 -> 0 with loop invariants. */
#pragma push
#pragma opt_loop_invariants on
// FUN_003B41A0
u32 FUN_003b41a0(u32 unused, s32 columns, s32 rows, s32 width, s32 height, s32 stride)
{
    GslListNode* nodes;
    u8* storage = NULL;
    u32 i;
    s32 j;
    s32 x;
    s32 y;
    s32 index;

    if (sFmGslCache.head != NULL && sFmGslCacheInitialized != 0) {
        return 0;
    }
    sFmGslCache.width = width;
    sFmGslCache.height = height;
    sFmGslCache.halfArea = width * height / 2;
    sFmGslCache.available = columns * rows;
    sFmGslCache.capacity = sFmGslCache.available;
    sFmGslCache.head = sFmGslCache.nodes = nodes = RwMalloc(sFmGslCache.capacity * sizeof(*nodes), 0x40000);
    K_ASSERT(nodes != NULL, 0x51);
    if (stride != 0) {
        sFmGslCache.storage = RwMalloc(stride * sFmGslCache.available, 0x40000);
        storage = sFmGslCache.storage;
        K_ASSERT(storage != NULL, 0x57);
    }
    for (i = 0; i < sFmGslCache.available - 1; i++) {
        GslListNode* list = sFmGslCache.head;
        list[i].next = &list[i + 1];
    }
    sFmGslCache.head[i].next = sFmGslCache.head;
    for (j = sFmGslCache.available - 1; j > 0; j--) {
        GslListNode* list = sFmGslCache.head;
        list[j].prev = &list[j - 1];
    }
    sFmGslCache.head->prev = &sFmGslCache.head[sFmGslCache.available - 1];
    index = 0;
    for (y = 0; y < rows; y++) {
        for (x = 0; x < columns; x++) {
            GslListNode* node = &sFmGslCache.head[index];
            if (node == NULL) {
                FUN_003b44a0();
                return 0;
            }
            node->index = index;
            node->left = x * width * 16;
            node->top = y * height * 16;
            node->right = node->left + width * 16;
            node->bottom = node->top + height * 16;
            if (storage != NULL) {
                node->storage = storage + index * stride;
            } else {
                node->storage = NULL;
            }
            index++;
        }
    }
    sFmGslCacheInitialized = 1;
    return 1;
}
#pragma pop

// FUN_003B44A0
u8 FUN_003b44a0(void)
{
  if (sFmGslCache.head == NULL) {
    return 0;
  }
  RwFree(sFmGslCache.nodes);
  RwFree(sFmGslCache.storage);
  sFmGslCache.head = NULL;
  return 1;
}
// FUN_003B4520
GslListNode* FUN_003b4520(void)
{
  GslListNode* node;
  node = sFmGslCache.head->next;
  if (node->index == 0) {
    node = 0;
  }
  else {
    node->prev->next = node->next;
    node->next->prev = node->prev;
    sFmGslCache.available = sFmGslCache.available - 1;
  }
  return node;
}
// FUN_003B4580
/* Returns the incremented node count. Retail leaves it live in $v0 at the jr,
 * which is why every void form colours the whole global-load chain $v1/$a0
 * instead of retail's $v0/$v1 (nd11 floor). Callers discard the result. */
s32 FUN_003b4580(GslListNode* node)
{
  GslListNode *head;
  GslListNode *next;
  s32 count;
  if (node == 0) {
    K_Assert("fmGslCont.c",0xc2);
  }
  head = sFmGslCache.head;
  next = head->next;
  node->prev = head;
  node->next = next;
  head->next = node;
  next->prev = node;
  count = sFmGslCache.available + 1;
  sFmGslCache.available = count;
  return count;
}
#pragma push
// measured: opt_propagation off preserves the allocation and size registers, nd 11 -> 0.
#pragma opt_propagation off
// FUN_003B45F0
GslPoolNode* FUN_003b45f0(int payloadSize, int count)
{
  GslPoolAllocation* base;
  GslPoolNode* next;
  GslPoolNode* node;
  int i;
  GslPoolAllocation* block;
  block = RwMalloc((payloadSize + sizeof(GslPoolNodeHeader)) * (count + 1) + sizeof(block->allocation), 0x40000);
  base = block;
  memcpy(&base->allocation, &block, sizeof(block));
  node = (GslPoolNode*)(base + 1);
  for (i = 0; i < count; i = i + 1) {
    node->header.index = i;
    next = (GslPoolNode*)(node->payload + payloadSize);
    node->header.next = next;
    node = next;
  }
  node->header.index = count;
  node->header.next = (GslPoolNode*)(base + 1);
  return node->header.next;
}
#pragma opt_propagation reset
#pragma pop
// FUN_003B46B0
void* fmGslContPopNode(GslPoolNode* pool)
{
  GslPoolNode* node;

  node = pool->header.next;
  if (node->header.index == 0) {
    return NULL;
  }
  pool->header.next = node->header.next;
  node->header.next = NULL;
  return node->payload;
}
// FUN_003B46F0
u32 fmGslContPushNode(void* payload, GslPoolNode* pool)
{
  GslPoolNode* node;

  if (payload == NULL) {
    return 0;
  }
  node = (GslPoolNode*)((GslPoolNodeHeader*)payload - 1);
  if (node->header.next != NULL) {
    return 0;
  }
  node->header.next = pool->header.next;
  pool->header.next = node;
  return 1;
}

// FUN_003B4740
u32 fmGslContFreeNode(GslPoolNode* pool)
{
    /* The allocation pointer is stored one word before the first node, the pool handle. */
    RwFree(((GslPoolAllocation*)pool - 1)->allocation);
    return 1;
}
// FUN_003B4770
void fmGslContSetupSubBlocks(FmGslContBlock* block, FmGslContCodeDir* dir)
{
    u8* bytes;
    s32 first;
    s32 second;

    /* The block is a byte stream; its header names the size of each sub-block. */
    bytes = (u8*)block;
    first = block->size0 + block->size1;
    second = first + block->size2;
    dir->nodes = (const FmGslContCodeNode*)(bytes + block->size0);
    dir->offsets = bytes + first;
    dir->codes = (u16*)(bytes + second);
}
// FUN_003B47B0
int fmGslContDecodeRun(u8* out, int runIndex, void* stream, const FmGslContCodeDir* dir)
{
  const FmGslContCodeNode* nodes;
  const u16* codes;
  u32 window;
  const u16* children;
  u32 startBit;
  u32 endBit;
  u32 position;
  s32 written;
  u32 wordIndex;
  s32 count;
  const u16* root;
  const FmGslContCodeNode* node;
  u16 childIndex;

  nodes = dir->nodes;
  written = 0;
  /* The stream table stores offsets unaligned. */
  memcpy(&startBit, dir->offsets + runIndex * sizeof(startBit), sizeof(startBit));
  memcpy(&endBit, dir->offsets + (runIndex + 1) * sizeof(endBit), sizeof(endBit));

  root = nodes->child;
  children = root;
  codes = dir->codes;
  position = startBit;
  wordIndex = position >> 4;
  /* A sentinel bit tells the loop when to refill the window. */
  window = (codes[wordIndex] | 0x10000) >> (position & 0xf);
  count = endBit - position;
  do {
    childIndex = children[window & 1];
    node = &nodes[childIndex];
    children = node->child;
    if (children[0] == 0) {
      memcpy(out + written, &children[1], 1);
      written++;
      children = root;
    }
    window >>= 1;
    if (window == 1) {
      wordIndex++;
      window = codes[wordIndex] | 0x10000;
    }
  } while (--count);

  DAT_007ce650 = written;
  return written;
}

// FUN_003B4920
void fmGslContPoolInit(FmGslContPool* pool, void* nodes, s32 count, s32 stride)
{
    s8 index;
    FmGslContNode* current;
    FmGslContNode* previous;
    FmGslContNode* next;

    index = 0;
    previous = NULL;
    current = nodes;
    do
    {
        // The pool accepts a caller-supplied record size (0x34 for ItfMesEntry).
        u8* storage = (u8*)current;

        current->previous = previous;
        next = (FmGslContNode*)(storage + stride);
        current->next = next;
        current->index = index;
        previous = current;
        current = next;
        count--;
        index++;
    } while (1 < count);

    current->previous = previous;
    current->next = NULL;
    current->index = index;
    pool->usedHead = NULL;
    pool->usedTail = NULL;
    pool->unusedHead = nodes;
    pool->unusedTail = current;
}
// FUN_003B49A0
void* fmGslContPoolAlloc(FmGslContPool* pool)
{
    FmGslContNode* node;
    FmGslContNode* nextFree;
    FmGslContNode* tail;

    node = pool->unusedHead;
    if (node == NULL)
    {
        return NULL;
    }

    nextFree = node->next;
    if (pool->usedHead != NULL)
    {
        node->previous = pool->usedTail;
        tail = pool->usedTail;
        tail->next = node;
    }
    else
    {
        node->previous = NULL;
        pool->usedHead = node;
    }
    node->next = NULL;
    pool->usedTail = node;
    if (nextFree != NULL)
    {
        nextFree->previous = NULL;
    }
    else
    {
        pool->unusedTail = NULL;
    }
    pool->unusedHead = nextFree;
    return node;
}

// FUN_003B4A20
void fmGslContPoolUnlink(void* entry, FmGslContPool* pool)
{
    FmGslContNode* node = entry;
    FmGslContNode* previous;
    FmGslContNode* next;

    previous = node->previous;
    next = node->next;
    if (previous != NULL)
    {
        previous->next = next;
    }
    else
    {
        pool->usedHead = next;
    }
    if (next != NULL)
    {
        next->previous = previous;
    }
    else
    {
        pool->usedTail = previous;
    }
    node->next = NULL;
    previous = pool->unusedTail;
    node->previous = previous;
    if (previous != NULL)
    {
        previous->next = node;
    }
    pool->unusedTail = node;
    if (pool->unusedHead == NULL)
    {
        pool->unusedHead = node;
    }
}

/* W377 six-knob/pair probe: opt_loop_invariants on improved FUN_003b4a90 from nd139/object160 to nd8/object164; window=176. */
#pragma opt_loop_invariants on
// FUN_003B4A90
void FUN_003b4a90(ItfMesRgba* out, int scaleR, int scaleG, int scaleB, int alpha, ItfMesRgba* in, int count)
{
  int red;
  int green;
  int blue;
  int limit;
  limit = 0xff0000;
  while (0 < count) {
    red = scaleR * in->r;
    green = scaleG * in->g;
    blue = scaleB * in->b;
    if (limit < red) {
      red = limit;
    }
    if (limit < green) {
      green = limit;
    }
    if (limit < blue) {
      blue = limit;
    }
    out->r = red >> 0x10;
    out->g = green >> 0x10;
    out->b = blue >> 0x10;
    out->a = alpha;
    count = count + -1;
    in = in + 1;
    out = out + 1;
  }
}
#pragma opt_loop_invariants reset
/* measured: retail hoists the vertex table base and the Z constant out of the 4-vertex loop. */
#pragma opt_loop_invariants on
// FUN_003B4B40
void FUN_003b4b40(const void* vertices, const ItfMesRgba* colors, const u8* positionIndices, const u8* colorIndices, u32 frameColor, s32 mode)
{
  const s32* positions = vertices;
  const s32* position;
  const s32* color;
  RwIm2DVertex* vertex;
  f32 recipZ;
  s32 i;

  recipZ = 1.0f / kwlnGetMainCamera()->nearPlane;
  i = 0;
  while (i < 4) {
    position = positions + (u32)*positionIndices * 2;
    color = (const s32*)(colors + (u32)*colorIndices);
    vertex = &DAT_0095aec0[i];

    vertex->u.els.scrVertex.x = (f32)(position[0] >> 4);
    vertex->u.els.scrVertex.y = (f32)(position[1] >> 3);
    vertex->u.els.scrVertex.z = RwIm2DGetNearScreenZ();
    vertex->u.els.color.r = (f32)color[0];
    vertex->u.els.color.g = (f32)color[1];
    vertex->u.els.color.b = (f32)color[2];
    vertex->u.els.color.a = (f32)color[3];
    vertex->u.els.recipZ = recipZ;

    i++;
    positionIndices++;
    colorIndices++;
  }

  RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
  RwRenderStateSet(rwRENDERSTATESHADEMODE, rwSHADEMODEGOURAUD);
  RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, 1);
  RwRenderStateSet(rwRENDERSTATESRCBLEND, rwBLENDSRCCOLOR);
  RwRenderStateSet(rwRENDERSTATEDESTBLEND, rwBLENDINVSRCALPHA);
  RpSkyRenderStateSet(2, (void*)0x44);
  RpSkyRenderStateSet(3, (void*)0x717FB);
  RwIm2DRenderPrimitive(rwPRIMTYPETRIFAN, DAT_0095aec0, 4);
}
#pragma opt_loop_invariants reset
// FUN_003B4D10
void FUN_003b4d10(s32* rect, ItfMesRgba* color, u32 frameColor, s32 edge, s32 mode)
{
  int inner;
  s32 positions[8];
  ItfMesRgba colors[2];
  inner = (rect[2] - rect[0]) - edge * 2;
  colors[0].r = color->r;
  colors[0].g = color->g;
  colors[0].b = color->b;
  colors[0].a = 0;
  colors[1].r = colors[0].r;
  colors[1].g = colors[0].g;
  colors[1].b = colors[0].b;
  colors[1].a = color->a;
  positions[0] = rect[0];
  positions[1] = rect[1];
  positions[2] = positions[0] + edge;
  positions[3] = positions[1];
  positions[4] = positions[2];
  positions[5] = rect[3];
  positions[6] = positions[0];
  positions[7] = positions[5];
  FUN_003b4b40(positions, colors, &DAT_007cd52c, DAT_006a2a28, frameColor, mode);
  positions[0] = positions[0] + edge;
  positions[2] = positions[2] + inner;
  positions[4] = positions[4] + inner;
  positions[6] = positions[6] + edge;
  FUN_003b4b40(positions, colors, &DAT_007cd52c, DAT_006a2a2c, frameColor, mode);
  positions[0] = positions[0] + inner;
  positions[2] = positions[2] + edge;
  positions[4] = positions[4] + edge;
  positions[6] = positions[6] + inner;
  FUN_003b4b40(positions, colors, &DAT_007cd52c, DAT_006a2a30, frameColor, mode);
}
// FUN_003B4E90


void FUN_003b4e90(void* rect, const void* resource, const void* work,
                  u32 color, s32 texture, u32 flags, s32 mode)



{

  return;

}
// FUN_003B4EA0


void FUN_003b4ea0(void* bounds, void* a, void* b, u32 color, u32 e, u32 mode)



{

  return;

}
// FUN_003B4EB0


void FUN_003b4eb0(void* rect, void* a, void* b, void* c, u32 d, u32 e, u32 f)



{

  return;

}
// FUN_003B4EC0


void FUN_003b4ec0(void* rect, void* a, void* b, void* c, u32 d, u32 e, u32 f)



{

  return;

}
// FUN_003B4ED0


void FUN_003b4ed0(u32 mode, u32 a, u32 b)



{

  return;

}
// FUN_003B4EE0
void func_003b4ee0(void)
{
  HCdvd* fontHandle;
  FclBankTable* bankTable;
  nmMesWindowInitCurrent();
  bankTable = fclBankManagerCreate();
  bankTable->task = kwlnTaskInitEx("fclBank", 0x18b0, 0, 0, fclBankManagerUpdateTask, NULL, NULL);
  frFontInitManager(0x100,0x100);
  kwlnTaskInitEx("fontMan", 0x1064, 0, 0, frFontUpdateFontManTask, frFontTaskDestroy, NULL);
  itfMesMngSetup();
  fclMiscCreateMsgAssistTask();
  fontHandle = H_Cdvd_Request("facility/i_mes_win01.spr",0);
  H_Cdvd_ReadSync(fontHandle);
  gItfMesWindowSprites = func_00112370("facility/i_mes_win01.spr");
}
