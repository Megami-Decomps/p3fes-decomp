#include "itfMesFrameDraw.h"
#include "h_cdvd.h"
#include "h_maestro.h"
#include "Kosaka/k_assert.h"
#include "temporary.h"
#include "include_asm.h"
#include "rw/rwplcore.h"
#include "Kernel/Kwln/kwln.h"
#include "fmGslContTwinTypes.h"
#include "nmCmdList.h"
#include "fmGslCont.h"
#include "frTagTable.h"
typedef int (*code)(...);
typedef u32 undefined3;
typedef u32 int3;
/* Pool node: doubly linked, with its slot index in the low byte of the third word. */
/* 6-byte node of the run-length code tree: two child indices, the second
 * of which doubles as the literal byte on a leaf (child[0] == 0). */
typedef struct FmGslContCodeNode
{
    u16 unused;        /* 0x00 */
    u16 child[2];      /* 0x02 */
} FmGslContCodeNode;

/* Per-run tables: the code tree, the bit-offset table and the bit words. */
typedef struct FmGslContCodeDir
{
    const FmGslContCodeNode* nodes; /* 0x00 */
    u8* offsets;       /* 0x04 */
    u16* codes;        /* 0x08 */
} FmGslContCodeDir;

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

typedef struct FmGslContPool
{
    FmGslContNode* freeHead;   // 0x00
    FmGslContNode* freeTail;   // 0x04
    FmGslContNode* first;      // 0x08
    FmGslContNode* last;       // 0x0c
} FmGslContPool;

/* Stream header of the gsl container: two sub-block sizes up front and a
 * third one after the 0x10 byte colour block. */
typedef struct FmGslContBlock
{
    s32 size0;        // 0x00
    s32 size1;        // 0x04
    u8 pad08[0x10];   // 0x08
    s32 size2;        // 0x18
} FmGslContBlock;

#define CONCAT13(a,b) ((((u32)(a) & 0xffu) << 24) | ((u32)(b) & 0x00ffffffu))

extern u32 DAT_007ce650;
extern MaestroBlobNode* gItfMesWindowSprites;
extern RwIm2DVertex DAT_0095aec0[4];
extern u32 DAT_007cd530;
extern u32 DAT_007cd538;
extern u8 DAT_007cd52c;
extern u8 DAT_006a2a28[];
extern u8 DAT_006a2a2c[];
extern u8 DAT_006a2a30[];
extern void FUN_003cfe50(void);
extern u32 FUN_003b18c0(void);
extern void FUN_003afa40(void);
extern u32 FUN_00194e10(void* slot, u32 priority, u32 flags, u32 mode, code update, code destroy, void* work);

#ifndef CONCAT44
#define CONCAT44(hi,lo) ((((u64)(hi)) << 32) | (u32)(lo))
#endif

/* Doubly linked cache-list node (0x20 bytes). The list head keeps the sentinel. */
typedef struct GslListNode
{
    s32 index;                  // 0x00. Slot zero is the sentinel
    s32 left;
    s32 top;
    s32 right;
    s32 bottom;
    u8* storage;
    struct GslListNode* prev;    // 0x18
    struct GslListNode* next;    // 0x1c
} GslListNode;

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

/* Four-int colour (r, g, b, a). */
typedef struct GslColor
{
    s32 r;
    s32 g;
    s32 b;
    s32 a;
} GslColor;

/* Free-list pool node: payload bytes follow. */
typedef struct GslPoolNode GslPoolNode;

typedef struct GslPoolNodeHeader
{
    s32 index;                  /* 0x00 */
    GslPoolNode* next;          /* 0x04 */
} GslPoolNodeHeader;

typedef char GslPoolNodeHeaderSize[(sizeof(GslPoolNodeHeader) == 8) ? 1 : -1];

struct GslPoolNode
{
    GslPoolNodeHeader header;
    u8 payload[];              /* 0x08. Runtime-sized payload follows each node header. */
};

/* The allocation address is saved immediately before the first node. */
typedef struct GslPoolAllocation
{
    struct GslPoolAllocation* allocation;
} GslPoolAllocation;

/* Region 0x390000-0x3CFFFF recovered prototypes */
void FUN_003b4b40(s32* positions, u32* colors, u8* positionIndices, u8* colorIndices, s32 unusedArg5, s32 unusedArg6);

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


int * fmGslContPopNode(int pool)



{

  int *node;

  int *head;

  

  head = (int *)pool;

  node = (int *)head[1];

  if (*node == 0) {

    node = (int *)0x0;

  }

  else {

    head[1] = node[1];

    node[1] = 0;

    node = node + 2;

  }

  return node;

}
// FUN_003B46F0
u32 fmGslContPushNode(void* payload, FmGslContPool* pool)
{
  FmGslContNode* node;

  if (payload == NULL) {
    return 0;
  }
  node = (FmGslContNode*)((FmGslContLinks*)payload - 1);
  if (node->next != NULL) {
    return 0;
  }
  node->next = pool->freeTail;
  pool->freeTail = node;
  return 1;
}

// FUN_003B4740
u32 fmGslContFreeNode(int payloadAddress)
{
    /* The allocation pointer is stored one word before the externally returned payload. */
    RwFree((void*)((FmGslAllocation *)(payloadAddress + -4))->allocation);
    return 1;
}
// FUN_003B4770
void fmGslContSetupSubBlocks(FmGslContBlock* block, u8** subBlocks)
{
    u8* bytes;
    s32 first;
    s32 second;

    /* The block is a byte stream; its header names the size of each sub-block. */
    bytes = (u8*)block;
    first = block->size0 + block->size1;
    second = first + block->size2;
    subBlocks[0] = bytes + block->size0;
    subBlocks[1] = bytes + first;
    subBlocks[2] = bytes + second;
}
// FUN_003B47B0
int fmGslContDecodeRun(u8* out, int runIndex, s32 streamHandle, FmGslContCodeDir* dir)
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
void fmGslContPoolInit(FmGslContPool* pool, u8* nodes, s32 count, s32 stride)
{
    s8 index;
    FmGslContNode* current;
    FmGslContNode* previous;
    FmGslContNode* next;

    index = 0;
    previous = NULL;
    current = (FmGslContNode*)nodes;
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
    pool->freeHead = NULL;
    pool->freeTail = NULL;
    pool->first = (FmGslContNode*)nodes;
    pool->last = current;
}
// FUN_003B49A0
FmGslContNode* fmGslContPoolAlloc(FmGslContPool* pool)
{
    FmGslContNode* node;
    FmGslContNode* nextFree;

    node = pool->first;
    if (node == NULL)
    {
        return NULL;
    }

    nextFree = node->next;
    if (pool->freeHead != NULL)
    {
        node->previous = pool->freeTail;
        pool->freeTail->next = node;
    }
    else
    {
        node->previous = NULL;
        pool->freeHead = node;
    }
    node->next = NULL;
    pool->freeTail = node;
    if (nextFree != NULL)
    {
        nextFree->previous = NULL;
    }
    else
    {
        pool->last = NULL;
    }
    pool->first = nextFree;
    return node;
}

// FUN_003B4A20
void fmGslContPoolUnlink(FmGslContNode* node, FmGslContPool* pool)
{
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
        pool->freeHead = next;
    }
    if (next != NULL)
    {
        next->previous = previous;
    }
    else
    {
        pool->freeTail = previous;
    }
    node->next = NULL;
    previous = pool->last;
    node->previous = previous;
    if (previous != NULL)
    {
        previous->next = node;
    }
    pool->last = node;
    if (pool->first == NULL)
    {
        pool->first = node;
    }
}

/* W377 six-knob/pair probe: opt_loop_invariants on improved FUN_003b4a90 from nd139/object160 to nd8/object164; window=176. */
#pragma opt_loop_invariants on
// FUN_003B4A90
void FUN_003b4a90(GslColor* out, int scaleR, int scaleG, int scaleB, int alpha, GslColor* in, int count)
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
void FUN_003b4b40(s32* positions, u32* colors, u8* positionIndices, u8* colorIndices, s32 unusedArg5, s32 unusedArg6)
{
  s32* position;
  s32* color;
  RwIm2DVertex* vertex;
  f32 recipZ;
  s32 i;

  recipZ = 1.0f / kwlnGetMainCamera()->nearPlane;
  i = 0;
  while (i < 4) {
    position = positions + (u32)*positionIndices * 2;
    color = (s32*)(colors + (u32)*colorIndices * 4);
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
void FUN_003b4d10(int* rect, u32* color, s32 layer, int edge, s32 blend)
{
  int inner;
  s32 positions[8];
  u32 colors[8];
  inner = (rect[2] - rect[0]) - edge * 2;
  colors[0] = color[0];
  colors[1] = color[1];
  colors[2] = color[2];
  colors[3] = 0;
  colors[4] = colors[0];
  colors[5] = colors[1];
  colors[6] = colors[2];
  colors[7] = color[3];
  positions[0] = rect[0];
  positions[1] = rect[1];
  positions[2] = positions[0] + edge;
  positions[3] = positions[1];
  positions[4] = positions[2];
  positions[5] = rect[3];
  positions[6] = positions[0];
  positions[7] = positions[5];
  FUN_003b4b40(positions, colors, &DAT_007cd52c, DAT_006a2a28, layer, blend);
  positions[0] = positions[0] + edge;
  positions[2] = positions[2] + inner;
  positions[4] = positions[4] + inner;
  positions[6] = positions[6] + edge;
  FUN_003b4b40(positions, colors, &DAT_007cd52c, DAT_006a2a2c, layer, blend);
  positions[0] = positions[0] + inner;
  positions[2] = positions[2] + edge;
  positions[4] = positions[4] + edge;
  positions[6] = positions[6] + inner;
  FUN_003b4b40(positions, colors, &DAT_007cd52c, DAT_006a2a30, layer, blend);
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
  u32* taskSlot;
  u32 task;
  FUN_003c7270();
  taskSlot = (u32 *)FUN_003cf120();
  task = FUN_00194e10((void*)&DAT_007cd530,0x18b0,0,0,
                             (code)FUN_003cfe50,0,0);
  *taskSlot = task;
  FUN_003af7a0(0x100,0x100);
  FUN_00194e10((void*)&DAT_007cd538,0x1064,0,0,
                      (code)FUN_003b18c0,
                      (code)FUN_003afa40,0);
  FUN_003a4ce0();
  FUN_003c88d0();
  fontHandle = H_Cdvd_Request("facility/i_mes_win01.spr",0);
  H_Cdvd_ReadSync(fontHandle);
  gItfMesWindowSprites = func_00112370("facility/i_mes_win01.spr");
}
