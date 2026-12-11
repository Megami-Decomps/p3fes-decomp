#ifndef FMGSLCONT_H
#define FMGSLCONT_H

#include "Utils.h"

/* Doubly linked node of the texture-cell cache (0x20 bytes: the cell's rectangle in 1/16 pixels, then the owner's data). The list head keeps the
 * sentinel (slot zero). fmGslContCacheAllocCell takes the first free cell, fmGslContCacheFreeCell gives one back. `storage` is the cell's pixel storage when the
 * cache was built with a stride; the font manager keeps its FrFontRasterRef there instead. */
typedef struct GslListNode
{
    s32 index;                  // 0x00. Slot zero is the sentinel
    s32 left;                   // 0x04
    s32 top;                    // 0x08
    s32 right;                  // 0x0c
    s32 bottom;                 // 0x10
    void* storage;              // 0x14
    struct GslListNode* prev;   // 0x18
    struct GslListNode* next;   // 0x1c
} GslListNode;

GslListNode* fmGslContCacheAllocCell(void);
s32 fmGslContCacheFreeCell(GslListNode* cell);

/* The font manager's pool of free glyph/line records: a ring of nodes whose payloads (runtime-sized) follow each (index, next) header.
 * fmGslContAllocNodes allocates it and returns the head node, which is the pool handle; the free stack hangs off the head's `next`. */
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

/* The itfMes entry pool: records of a caller-chosen size (0x34 for ItfMesEntry) whose first bytes are the links (previous, next, index);
 * Alloc moves one from the unused list to the used list, Unlink moves it back. The records are the caller's type, so the pool
 * and its entry points hold untyped pointers. */
typedef struct FmGslContPool
{
    void* usedHead;        /* 0x00 */
    void* usedTail;        /* 0x04 */
    void* unusedHead;      /* 0x08 */
    void* unusedTail;      /* 0x0c */
} FmGslContPool;

void fmGslContPoolInit(FmGslContPool* pool, void* nodes, s32 count, s32 stride);
void* fmGslContPoolAlloc(FmGslContPool* pool);
void fmGslContPoolUnlink(void* entry, FmGslContPool* pool);

GslPoolNode* fmGslContAllocNodes(s32 payloadSize, s32 count);
u32 fmGslContPushNode(void* payload, GslPoolNode* pool);
void* fmGslContPopNode(GslPoolNode* pool);

u8 fmGslContCacheDestroy(void);
u32 fmGslContFreeNode(GslPoolNode* pool);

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

/* Stream header of the gsl container: two sub-block sizes up front and a
 * third one after the 0x10 byte colour block. */
typedef struct FmGslContBlock
{
    s32 size0;        // 0x00
    s32 size1;        // 0x04
    u8 pad08[0x10];   // 0x08
    s32 size2;        // 0x18
} FmGslContBlock;

void fmGslContSetupSubBlocks(FmGslContBlock* block, FmGslContCodeDir* dir);
int fmGslContDecodeRun(u8* out, int runIndex, void* stream, const FmGslContCodeDir* dir);

void fmGslContDrawQuadGridNoop(void* rect, void* a, void* b, void* c, u32 d, u32 e, u32 f);

void fmGslContDrawQuadSidesNoop(void* rect, void* a, void* b, void* c, u32 d, u32 e, u32 f);

void fmGslContMessageBandDrawNoop(u32 mode, u32 a, u32 b);

void fmGslContDrawTiledEdgeNoop(void* bounds, void* a, void* b, u32 color, u32 e, u32 mode);

#endif