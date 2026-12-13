#include "Kosaka/k_assert.h"
#include "frFontIds.h"
#include "temporary.h"
#include "include_asm.h"
#include "fr_font_internal.h"
#include "Kernel/Kwln/kwln.h"
#include "frFontRaster.h"
#include "rwEngineCalls.h"
typedef u32 undefined3;
typedef u32 int3;
#define CONCAT13(a,b) ((((u32)(a) & 0xffu) << 24) | ((u32)(b) & 0x00ffffffu))

/* See docs/bindings.md for permutation checks and the nine palette windows ending at the tag callbacks. */
extern u8 sFrFontRasterPalettes[];
extern u16 sFrFontRasterNibbleSwizzle[];
extern FrFontRasterCache *sFrFontRasterCache;

#ifndef CONCAT44
#define CONCAT44(hi,lo) ((((u64)(hi)) << 32) | (u32)(lo))
#endif

/* Region 0x390000-0x3CFFFF recovered prototypes */
u32 frFontRasterFindEntry(u32 key,int palette);
u32 frFontRasterAllocEntry(u32 glyphIndex,u32 glyphData,u32 palette);
void frFontRasterUploadGlyph(FrFontRasterEntry* entry,u8 *glyphData,int palette);

/* Hoist the final-slot bound out of the free-list constructor loop (nd 7 -> 0). */
#pragma push
#pragma opt_loop_invariants on
/* Call once with a positive count. Replace sFrFontRasterCache without freeing an old cache; allocation must
 * succeed. Link all entries on the free list and create a 32x32 4-bit raster for each. Raster failure logs and
 * retries the same entry. */
// FUN_003B35E0
void frFontRasterCreateCache(int entryCount)
{
  int i;
  u32 size;
  FrFontRasterCache* cache;
  FrFontRasterEntry* node;
  RwRaster* raster;
  FrFontRasterEntry* current;
  size = entryCount * sizeof(FrFontRasterEntry) + sizeof(FrFontRasterCache);
  if (sFrFontRasterCache != NULL) {
    K_Assert("frFontRaster.c", 0x24);
  }
  cache = RwMalloc(size, rwMEMHINTDUR_GLOBAL);
  sFrFontRasterCache = cache;
  memset(cache, 0, size);
  sFrFontRasterCache->count = entryCount;
  sFrFontRasterCache->entries = (FrFontRasterEntry *)(sFrFontRasterCache + 1);
  node = sFrFontRasterCache->entries;
  node->bitmap = node->pixels;
  sFrFontRasterCache->freeHead = node;
  i = 0;
  for (; i < entryCount - 1; i++) {
    node->next = (FrFontRasterEntry *)(node->bitmap + sizeof(node->pixels));
    node = node->next;
    node->bitmap = node->pixels;
  }
  sFrFontRasterCache->freeTail = node;
  current = sFrFontRasterCache->freeHead;
  while (current != NULL) {
    raster = RwRasterCreate(0x20, 0x20, 4, (rwRASTERTYPETEXTURE | rwRASTERFORMATPAL4 | rwRASTERFORMAT8888));
    current->texture = raster;
    if (raster == NULL) {
      printf("raster create false\n");
    } else {
      current = current->next;
    }
  }
}
#pragma pop
// FUN_003B3740


void frFontRasterDestroyCache(void)



{

  RwFree(sFrFontRasterCache);

  sFrFontRasterCache = NULL;

  return;

}
/* Ages the active entries (age - 1, unless the entry is marked KEEP_WHILE_REFERENCED and still referenced) and moves the ones whose age goes below zero
 * to the free list: age-based expiry, not a strict LRU (a hit only sets age to 1 without reordering, and the free head becomes the active tail). */
// FUN_003B3770
void frFontRasterEvictExpired(void)
{
  FrFontRasterEntry *next;
  FrFontRasterEntry *previous;
  FrFontRasterEntry *current;

  previous = 0;
  next = sFrFontRasterCache->activeHead;
  while ((current = next) != 0) {
    if (((current->flags & FRFONT_RASTER_KEEP_WHILE_REFERENCED) == 0) || (current->references == 0)) {
      current->age = current->age - 1;
    }
    if (current->age < 0) {
      if (previous == 0) {
        sFrFontRasterCache->activeHead = current->next;
        if (sFrFontRasterCache->activeHead == 0) {
          sFrFontRasterCache->activeTail = 0;
        }
        if (sFrFontRasterCache->freeTail != 0) {
          sFrFontRasterCache->freeTail->next = current;
          sFrFontRasterCache->freeTail = current;
        } else {
          sFrFontRasterCache->freeTail = current;
          sFrFontRasterCache->freeHead = current;
        }
        current->next = 0;
        previous = 0;
        next = sFrFontRasterCache->activeHead;
      } else if (current->next == 0) {
        sFrFontRasterCache->activeTail = previous;
        previous->next = 0;
        if (sFrFontRasterCache->freeTail != 0) {
          sFrFontRasterCache->freeTail->next = current;
          sFrFontRasterCache->freeTail = current;
        } else {
          sFrFontRasterCache->freeTail = current;
          sFrFontRasterCache->freeHead = current;
        }
        current->next = 0;
        next = 0;
      } else {
        previous->next = current->next;
        if (sFrFontRasterCache->freeTail != 0) {
          sFrFontRasterCache->freeTail->next = current;
          sFrFontRasterCache->freeTail = current;
        } else {
          sFrFontRasterCache->freeTail = current;
          sFrFontRasterCache->freeHead = current;
        }
        current->next = 0;
        next = previous->next;
      }
    } else {
      previous = current;
      next = current->next;
    }
  }
}
/* measured: loop-invariant hoisting plus lifetime analysis give retail's saved-register order (nd 140 -> 0). */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
// FUN_003B38F0
u32 frFontRasterDrawGlyph(int xFixed, int y, float depthBias, FrFontGlyphData *glyph, int palette, u32 width, u32 height, s32 color)
{
    RwIm2DVertex vertices[4];
    f32 originX;
    f32 originY;
    f32 reciprocal;
    f32 depthZ;
    f32 right;
    f32 bottom;
    f32 extentX;
    f32 extentY;
    u32 opacity;
    FrFontRasterRef *replacement;
    FrFontRasterEntry *raster;
    s32 vertexIndex;
    s32 redShifted;
    s32 greenShifted;
    s32 blueShifted;

    originX = (f32)xFixed / 16.0f;
    originY = (f32)y / 8.0f;
    reciprocal = 1.0f / kwlnGetMainCamera()->nearPlane;
    opacity = color & 0xFF;
    {
        RwV2d texture[4] = {{0.0f, 0.0f}, {1.0f, 0.0f}, {0.0f, 1.0f}, {1.0f, 1.0f}};
        {
            RwV2d corners[4] = {0};
            corners[0].x = originX;
            corners[0].y = originY;
            extentX = (f32)(u32)width;
            right = originX + extentX;
            corners[1].x = right;
            corners[1].y = originY;
            corners[2].x = originX;
            extentY = (f32)(u32)height;
            bottom = originY + extentY;
            corners[2].y = bottom;
            corners[3].x = right;
            corners[3].y = bottom;
            if (glyph->raster == NULL) {
                K_Assert("frFontRaster.c", 0x99);
            }
            raster = glyph->raster->entry;
            if (raster->palette != palette) {
                replacement = frFontGetGlyphRaster(glyph, raster->key);
                glyph->raster->refCount -= 1;
                {
                    FrFontRasterRef *previous = glyph->raster;
                    if ((previous != NULL) && (previous->refCount == 0)) {
                        FrFontRasterEntry *previousRaster = previous->entry;
                        if (previousRaster != NULL) {
                            previousRaster->flags &= ~1;
                            previousRaster->references = 0;
                        }
                        fmGslContCacheFreeCell(previous->cacheNode);
                        gFrFontManager.rasterCount -= 1;
                    }
                }
                glyph->raster = replacement;
                raster = replacement->entry;
            }
            raster->flags |= FRFONT_RASTER_KEEP_WHILE_REFERENCED;
            if (opacity == 0) {
                return 0;
            }
            memset(vertices, 0, 0x100);
            depthZ = RwIm2DGetNearScreenZ() - depthBias;
            /* Unpacks the shifted color channels once; each byte is converted to float where it is stored. */
            vertexIndex = 0;
            redShifted = (u32)color >> 24;
            greenShifted = (u32)color >> 16;
            blueShifted = (u32)color >> 8;
            while (vertexIndex < 4) {
                RwIm2DVertex *vertex;
                RwV2d *uv;
                RwV2d *position;
                vertex = &vertices[vertexIndex];
                vertex->u.els.scrVertex.z = depthZ;
                vertex->u.els.recipZ = reciprocal;
                uv = &texture[vertexIndex];
                vertex->u.els.u = uv->x;
                vertex->u.els.v = uv->y;
                vertex->u.els.color.r = (f32)(u8)redShifted;
                vertex->u.els.color.g = (f32)(u8)greenShifted;
                vertex->u.els.color.b = (f32)(u8)blueShifted;
                vertex->u.els.color.a = (f32)opacity;
                position = &corners[vertexIndex];
                vertex->u.els.scrVertex.x = position->x;
                vertex->u.els.scrVertex.y = position->y;
                vertexIndex += 1;
            }
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, raster->texture);
            RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, vertices, 4);
            return 0;
        }
    }
}
#pragma pop
#pragma opt_lifetimes reset
#pragma opt_loop_invariants reset
// FUN_003B3D60


u32 frFontFindOrLoadEntry(u32 key, u32 glyphData, u32 palette)
{
  u32 entry;

  entry = frFontRasterFindEntry(key, palette);
  if (entry == 0) {
    entry = frFontRasterAllocEntry(key, glyphData, palette);
    if (entry == 0) {
      return 0;
    }
  }
  return entry;
}

// FUN_003B3DD0


u32 frFontRasterLookup(u32 key, int palette)
{
  u32 entry;

  entry = frFontRasterFindEntry(key, palette);
  if (entry == 0) {
    return 0;
  }
  return entry;
}

// FUN_003B3E00


u32 frFontRasterFindEntry(u32 key, int palette)
{
  FrFontRasterEntry *entry;

  for (entry = sFrFontRasterCache->activeHead; entry != NULL; entry = entry->next) {
    if (entry->key == key && entry->palette == palette) {
      entry->age = 1;
      entry->flags |= FRFONT_RASTER_KEEP_WHILE_REFERENCED;
      return (u32)entry;
    }
  }
  return 0;
}

/* Supply 512 readable glyph bytes. Return 0 if the free list is empty; otherwise move its head to the active tail,
 * upload the glyph and palette and copy those bytes into the entry. Return its address with age 1 and zero
 * references. */
// FUN_003B3E60
u32 frFontRasterAllocEntry(u32 glyphIndex,u32 glyphData,u32 palette)
{
  FrFontRasterEntry* entry;

  if (glyphData == 0) {
    K_Assert("frFontRaster.c",0x123);
  }
  entry = sFrFontRasterCache->freeHead;
  if (entry != NULL) {
    sFrFontRasterCache->freeHead = entry->next;
    if (sFrFontRasterCache->freeHead == NULL) {
      sFrFontRasterCache->freeTail = NULL;
    }
    entry->next = NULL;
    if (sFrFontRasterCache->activeTail != NULL) {
      sFrFontRasterCache->activeTail->next = entry;
      sFrFontRasterCache->activeTail = entry;
    }
    else {
      sFrFontRasterCache->activeTail = entry;
      sFrFontRasterCache->activeHead = entry;
    }
    entry->references = 0;
  }
  if (entry == NULL) {
    return 0;
  }
  frFontRasterUploadGlyph(entry,(u8 *)glyphData,palette);
  entry->key = glyphIndex;
  entry->age = 1;
  entry->flags = entry->flags | FRFONT_RASTER_KEEP_WHILE_REFERENCED;
  FUN_00521250(entry->bitmap,glyphData,0x200);
  entry->references = 0;
  return (u32)entry;
}
/* Swizzle a 32x32 4-bit glyph into the raster, low nibble first. Copy the selected 64-byte palette and store its
 * index as a short. NULL glyph data logs, calls K_Assert and returns without changing the entry. */
// FUN_003B3F90
void frFontRasterUploadGlyph(FrFontRasterEntry* entry, u8* glyphData, int palette)

{
  short first;
  short second;
  RwUInt8 *decoded;
  short* pairSource;
  u32 glyphRow;
  u16* pairDestination;
  u32 row;
  int count;
  u32 base;
  u32 outer16;
  u32 inner16;
  u32 rowOffset;
  u8 rawByte;
  int shift;
  int packedOffset;
  u8* source;
  u8* destination;
  u16 rowTable[128];

  if (glyphData == NULL) {
    printf("font data none!!!!!!!!!!!!!!!!!!!!!!\n");
    K_Assert("frFontRaster.c",0x179);
    return;
  }
  pairSource = (short *)sFrFontRasterNibbleSwizzle;

  pairDestination = rowTable;
  count = 0x40;
  do {
    first = *pairSource;
    second = pairSource[1];
    pairSource = pairSource + 2;
    count = count + -1;
    *pairDestination = first;
    pairDestination[1] = second;
    pairDestination = pairDestination + 2;
  } while (0 < count);

  source = glyphData;
  decoded = func_004ce200(entry->texture,0,9);

  for (row = 0; (int)row < 0x20; row = row + 1) {
    glyphRow = 0;
    outer16 = row & 0xffff;
    pairDestination = rowTable + ((int)(outer16 & 7) >> 2) * 0x40 + (outer16 & 3) * 0x10;
    base = ((int)outer16 >> 2) * 0x80;

    while ((int)glyphRow < 0x20) {
      inner16 = glyphRow & 0xffff;

      packedOffset = (u32)pairDestination[inner16 & 0xf];
      rowOffset = ((int)inner16 >> 4) * 0x20;
      rowOffset += base;
      packedOffset = (packedOffset + (rowOffset & 0xffffU)) & 0xffff;
      destination = decoded + ((int)packedOffset >> 1);
      shift = *source >> ((glyphRow & 1) << 2);
      rawByte = shift & 0xf;
      if ((packedOffset & 1) == 0) {
        *destination = rawByte;
      }
      else {
        *destination = *destination | (u8)((rawByte << 4) & 0xf0);
      }

      if ((glyphRow & 1) != 0) {
        source = source + 1;
      }

      glyphRow = glyphRow + 1;
    }
  }

  func_004cde00(entry->texture);

  decoded = func_004cdf30(entry->texture,1);

  if (decoded == NULL) {
    K_Assert("frFontRaster.c",0x1ac);
  }

  FUN_00521250(decoded,sFrFontRasterPalettes + palette * 0x40,0x40);

  func_004cde40(entry->texture);

  entry->palette = (short)palette;

  return;
}
