#include "Kosaka/k_assert.h"
#include "frFont.h"
#include "include_asm.h"
#include "frFontIds.h"
extern void H_PrintMessageForever();
#include "temporary.h"
#include "rw/rwplcore.h"
#include "temporary.h"
#include "fr_font_internal.h"
#include "itfMesCmd.h"
#include "h_cdvd.h"
#include "h_maestro.h"
#include "h_snd.h"
#include "dds3Process.h"
/* Declarations the P4 twin bodies below need (tools/twin_cleanup.py). */


#define CONCAT13(a,b) ((((u32)(a) & 0xffu) << 24) | ((u32)(b) & 0x00ffffffu))
/* The font layout state is carried by the command context (include/itfMesCmd.h). */

typedef s32 (*FrFontTagHandler)(u32 tag, void* context);
extern FrFontTagHandler gFrFontTagHandlers[76]; /* The callback table stays in retail .data. */
/* Signed heights at 0x7cd4f8. Slots 0 and 1 share font data, not height. System manager slot 8 is not a ninth
 * element: retail glyph indexing at 8 reads the low byte of mutable gFrFontGlyphFlags. */
extern s8 gFrFontSlotHeights[8];

/* Empty string used when creating a fresh line in the text interpreter. */
static char sFrFontEmptyText[4] = {0};

#ifndef CONCAT44
#define CONCAT44(hi,lo) ((((u64)(hi)) << 32) | (u32)(lo))
#endif

/* Region 0x390000-0x3CFFFF recovered prototypes */


















































/* The font set-up and shutdown pair (0x003af7a0, 0x003afa40) lies in front of the font code proper. It sat in
 * frTagTable.c, whose #include of this part follows it directly, so the code order of the unit is unchanged. */
/* Index of the highest set bit of a value; zero maps to zero. The font setup derives its cache
 * shifts from it three times. */
static inline u8 frFontLog2(u32 value)
{
    s32 bits;

    bits = 0;
    if (value == 0) {
        return 0;
    }
    while (value != 0) {
        value >>= 1;
        bits++;
    }
    return bits - 1;
}

/* Installs a loaded font resource into font slot `slotId` (frFontSlotLoad with the resource argument). */
// Provisional name: whether the slot owns the buffer or the loaded file stays cache-owned; the P4 twin spells it LoadData
// FUN_003AF770
void frFontSlotLoadResource(int slotId, int resource)
{
  frFontSlotLoad(slotId, 0, resource);
}

/* measured: frFontInitManager 26 edits -> 0 with opt_loop_invariants on (retail hoists the manager base out of the clear loops). */
#pragma push
#pragma opt_loop_invariants on
/* Initialise the font manager: load the default font, create the glyph cache and node pools, compute the layout
 * constants. */
// FUN_003AF7A0
void frFontInitManager(s32 cacheWidth, s32 poolCount)
{
    s32 columns;
    s32 i;
    s32 j;
    s32 k;
    s32 l;

    gFrFontManager.rasterCount = 0;
    gFrFontManager.glyphCount = 0;
    gFrFontManager.lineCount = 0;
    for (i = 0; i < 9; i++) {
        gFrFontManager.slots[i].glyphData = NULL;
    }
    columns = cacheWidth / 16;
    gFrFontManager.cacheSize = 0x200;
    gFrFontManager.cacheShift = frFontLog2(gFrFontManager.cacheSize);
    gFrFontManager.cacheStride = 1 << (frFontLog2(columns << 5) + 1);
    gFrFontManager.cacheStrideShift = frFontLog2(gFrFontManager.cacheStride);
    for (j = 0; j < 6; j++) {
    }
    gFrFontManager.cacheRows = gFrFontManager.cacheSize >> 6;
    for (k = 0; k < 2; k++) {
        gFrFontManager.lineHeads[k] = NULL;
    }
    fmGslContCacheInit(gFrFontManager.cacheBlock, 0x10, columns, 0x20, 0x20, 0x10);
    gFrFontManager.glyphPool = fmGslContAllocNodes(0x2c, poolCount * 4);
    gFrFontManager.linePool = fmGslContAllocNodes(0x44, poolCount);
    frFontLoadDefaultFont();
    frFontLoadClutStub();
    for (l = 0; l < 0x20; l++) {
        gFrFontTextSlots[l] = NULL;
    }
    printf("clear texarea  :%s\n", "frFont.c");
    gFrFontUnusedColumnWidth = columns * 16;
    frFontRasterCreateCache(poolCount);
}
#pragma pop

// FUN_003AFA40 MATCHING


void frFontTaskDestroy(KwlnTask* task)
{
  frFontReleaseSlots();
  frFontListRelease(gFrFontManager.lineHeads[0]);
  frFontListRelease(gFrFontManager.lineHeads[1]);
  fmGslContFreeNode(gFrFontManager.glyphPool);
  fmGslContFreeNode(gFrFontManager.linePool);
  fmGslContCacheDestroy();
  H_NoopOneArg(gFrFontManager.workMemory[0]);
  H_NoopOneArg(gFrFontManager.workMemory[1]);
  frFontRasterDestroyCache();
}

#undef frFontTaskDestroy

/* Declarations the P4 twin bodies below need (tools/twin_cleanup.py). */

#undef frFontSlotLoad
/* Installs a font binary into font slot `slotId`: reads the header, the two optional size-prefixed blocks and the
 * glyph table pointers into the FrFontSlot. */
// FUN_003AFAD0
void frFontSlotLoad(int slotId, int fontData, int resource)
{
  u8 id;
  FrFontSlot *slot;
  FrFontFileHeader *header;
  u8 *data;
  int offset;

  if ((fontData == 0) && (resource != 0)) {
    fontData = resource;
  }
  if (fontData == 0) {
    K_Assert("frFont.c", 0x3ff);
  }
  id = slotId;
  slot = &gFrFontManager.slots[id];
  if (id >= 9) {
    H_PrintMessageForever("FONT SYS : Illegal style no error.(%x)\n", id);
  }
  slot->resource = (void *)resource;
  slot->font_data = (FrFontFileHeader *)fontData;
  header = (FrFontFileHeader *)fontData;
  data = (u8 *)fontData;
  offset = header->dataOffset + header->entryCount * 0x40;
  if (header->hasBlocks != 0) {
    slot->block0_size = *(u32 *)(data + offset);
    slot->block0 = data + (offset + 4);
    offset += slot->block0_size + 4;
    slot->block1_size = *(u32 *)(data + offset);
    slot->block1 = data + (offset + 4);
    offset += slot->block1_size + 4;
  } else {
    slot->block0_size = 0;
    slot->block0 = NULL;
    slot->block1_size = 0;
    slot->block1 = NULL;
  }
  slot->unused18 = (u32)(data + offset);
  printf("font trans ADDR=0x%x tbloffset=0x%x fontNum=%d\n", data + offset, offset,
               slot->font_data->glyphCount);
  slot->glyphData = (u8 *)fontData +
                 (offset + slot->font_data->glyphCount * 4);
}
// FUN_003AFC30
void frFontSlotFree(u32 slot)
{
    RwFree(gFrFontManager.slots[slot & 0xff].resource);
}
/* Request and read font/font0.fnt synchronously and load it into the default slot. */
// FUN_003AFC70
void frFontLoadDefaultFont(void)
{
    HCdvd* cdvd;
    void* fontData;
    u32 fileSize;

    if (gFrFontManager.slots[0].glyphData != NULL) {
        printf("abort2!! FONT SYS : Style %x have been allocated.\n", 0);
    }

    if (gFrFontManager.allocations[0] == NULL) {
        cdvd = H_Cdvd_Request("font/font0.fnt", 0);
        gFrFontManager.allocations[0] = cdvd;
        H_Cdvd_ReadSync(cdvd);
        fontData = H_Cdvd_CacheFindFile("font/font0.fnt", &fileSize);
        frFontSlotLoad(0, 0, (u32)fontData);
    }

    gFrFontManager.slots[1] = gFrFontManager.slots[0];
    gFrFontManager.slots[2] = gFrFontManager.slots[0];
    gFrFontManager.slots[3] = gFrFontManager.slots[0];
    gFrFontManager.slots[4] = gFrFontManager.slots[0];
    gFrFontManager.slots[5] = gFrFontManager.slots[0];

    gFrFontHeightScale = 0;
    gFrFontWidthScale = 0;
}

#undef frFontReleaseSlots
/* W340 loop probe: opt_loop_invariants on; without nd=61/object=284, with nd=2/object=288; window=288. */
#pragma opt_loop_invariants on
/* Scan all nine font slots. For each with glyph data, zero unused18. Only if a CDVD allocation exists, destroy it
 * and clear the allocation, resource and glyph data pointers. */
// FUN_003AFE30
void frFontReleaseSlots(void)
{
  s32 i;
  s32 checkedIndex;
  u8 slotIndex;
  FrFontSlot *slot;

  for (i = 0; i < 9; i++) {
    slot = &gFrFontManager.slots[i];
    if (slot->glyphData != NULL) {
      checkedIndex = (u8)i;
      if (checkedIndex >= 9) {
        H_PrintMessageForever("FONT SYS : Illegal style no error.(%x)\n", checkedIndex);
      }

      slotIndex = (u8)i;
      slot = &gFrFontManager.slots[slotIndex];
      if (slot->glyphData == NULL) {
        K_Assert("frFont.c", 0x432);
      }

      if (gFrFontManager.allocations[(u8)i] != NULL) {
        H_Cdvd_Destroy(gFrFontManager.allocations[(u8)i]);
        gFrFontManager.allocations[(u8)i] = NULL;
        printf("font cdvd free StyleNo=%d\n", checkedIndex);
        slot->resource = NULL;
        slot->glyphData = NULL;
      }
        slot->unused18 = 0;
    }
  }
}
#pragma opt_loop_invariants reset
#undef frFontLoadClutStub
// FUN_003AFF50 MATCHING
void frFontLoadClutStub(void)
{
  int col;
  int row;

  for (row = 0; row < 6; row = row + 1) {
    for (col = 0; col < 0x10; col = col + 1) {
    }
    printf("load clut data for font :%s\n", "frFont.c");
  }
  return;
}

#undef frFontListReleaseWhenFadedAlt
// FUN_003AFFD0
FrFontLineLayout* frFontListReleaseWhenFadedAlt(FrFontLineLayout* list)
{
    s8 fading = frFontFadeNodes(list);
    if (fading != 0)
    {
        return list;
    }
    return frFontListRelease(list);
}
/* Releases a whole font list: for every line frees its glyph nodes (dropping the raster reference counts) and
 * returns the nodes to the glyph and line pools. */
// FUN_003B0030
FrFontLineLayout* frFontListRelease(FrFontLineLayout* line)
{
  FrFontGlyphData* glyph;
  FrFontGlyphData* nextGlyph;
  FrFontLineLayout* nextLine;
  FrFontRasterRef* ref;
  FrFontRasterEntry* raster;

  if (line == NULL) {
    return line;
  }
  while (line != NULL) {
    glyph = line->glyphs;
    while (glyph != NULL) {
      nextGlyph = glyph->next;
      if (glyph->skipRasterRelease == 0) {
        glyph->raster->refCount--;
        ref = glyph->raster;
        if (ref != NULL && ref->refCount == 0) {
          raster = ref->entry;
          if (raster != NULL) {
            raster->flags &= ~1u;
            raster->references = 0;
          }
          fmGslContCacheFreeCell(ref->cacheNode);
          gFrFontManager.rasterCount--;
        }
      }
      fmGslContPushNode(glyph, gFrFontManager.glyphPool);
      glyph = nextGlyph;
      gFrFontManager.glyphCount--;
    }
    nextLine = line->prev;
    fmGslContPushNode(line, gFrFontManager.linePool);
    line = nextLine;
    gFrFontManager.lineCount--;
  }
  return NULL;
}
#undef frFontListReleaseWhenFaded
// FUN_003B0170
FrFontLineLayout* frFontListReleaseWhenFaded(FrFontLineLayout* list)
{
    s8 fading = frFontFadeNodes(list);
    if (fading != 0)
    {
        return list;
    }
    return frFontListRelease(list);
}
#undef frFontComputeGlyphMetrics
/* measured: frFontComputeGlyphMetrics nd 205 -> 0 with opt_propagation off (retail forms the right-edge pointer with its own addiu). */
#pragma push
#pragma opt_propagation off
/* Set a glyph node's width, height and advance from its slot's height and, for block-indexed fonts, the glyph's
 * bearings in the font file blocks. */
// FUN_003B01D0
void frFontComputeGlyphMetrics(FrFontGlyphData* glyph, s32 glyphIndex)
{
    FrFontSlot* slot;
    s32 offset;
    s8* block;
    s8* second;
    s32 left;
    s32 right;
    s32 glyphId;
    s32 x;
    s32 width;

    slot = &gFrFontManager.slots[glyph->slot];
    glyph->width = gFrFontSlotHeights[glyph->slot];
    glyph->height = gFrFontSlotHeights[glyph->slot];
    glyph->advance = gFrFontSlotHeights[glyph->slot];
    if ((glyph->flags & 1) != 0 && slot->font_data->hasBlocks != 0) {
        offset = glyphIndex * 2;
        if (offset < slot->block0_size) {
            block = slot->block0;
            second = block + 1;
            right = second[offset];
            if (right != 0) {
                left = block[offset];
                x = left * 16;
                width = right - left;
                glyphId = offset >> 1;
                switch (glyphId + 0x20) {
                case 0x31:
                case 0x21:
                    x -= 0x20;
                    width += 4;
                    break;
                }
                if (glyphId >= 0x1c6) {
                    width += 3;
                } else {
                    width += 2;
                }
                glyph->x = -x * gFrFontSlotHeights[glyph->slot] / 32;
                glyph->advance = width * gFrFontSlotHeights[glyph->slot] / 32;
                if (gFrFontWidthScale > 0) {
                    glyph->width = glyph->width * gFrFontWidthScale / 128;
                    glyph->advance = glyph->advance * gFrFontWidthScale / 128;
                }
                if (gFrFontHeightScale > 0) {
                    glyph->height = glyph->height * gFrFontHeightScale / 128;
                }
            }
        }
    }
}
#pragma pop
#undef frFontAllocRasterRef
// FUN_003B03A0
FrFontRasterRef *frFontAllocRasterRef(u32 width, u32 height, void *data, u32 mode)
{
  FrFontRasterRef *ref;
  GslListNode *node;

  node = fmGslContCacheAllocCell();
  if (node == NULL) {
    K_Abort("FONT SYS : GS buffer over flow.\n", "frFont.c", 0x63f);
  }
  ref = node->storage;
  if (ref == NULL) {
    K_Assert("frFont.c", 0x644);
  }
  ref->refCount = 1;
  ref->cacheNode = node;
  return ref;
}
#undef frFontGetGlyphRaster
/* Raster cache key: glyph index and palette, not the font slot. A hit shares an existing reference
 * (refCount + 1) or allocates just the reference without decoding again (frFontAllocRasterRef ignores the
 * unset data argument). A miss decodes bits [offsets[i], offsets[i+1]) of the slot's glyph data, low bit
 * first through six-byte code nodes, into a 0x200-byte buffer. The decoder does not bound its output
 * length. */
// FUN_003B0430
FrFontRasterRef *frFontGetGlyphRaster(FrFontGlyphData *glyph, u32 glyphIndex)
{
    u32 width;
    FrFontRasterRef* ref;
    u8* buffer;
    FrFontRasterEntry* entry;
    FrFontSlot* slot;
    FmGslContCodeDir codeDir;

    if ((entry = (FrFontRasterEntry*)frFontRasterLookup(glyphIndex, glyph->palette)) != NULL && entry->references != NULL) {
        ref = entry->references;
        ref->refCount++;
        return ref;
    }
    if (entry == NULL) {
        slot = &gFrFontManager.slots[glyph->slot];
        buffer = RwMalloc(0x200, rwMEMHINTDUR_GLOBAL);
        fmGslContSetupSubBlocks(slot->glyphData, &codeDir);
        fmGslContDecodeRun(buffer, glyphIndex, slot->glyphData, &codeDir);
        entry = (FrFontRasterEntry*)frFontFindOrLoadEntry(glyphIndex, (u32)buffer, glyph->palette);
        if (entry == NULL) {
            K_Assert("frFont.c", 0x6c2);
        }
        RwFree(buffer);
        buffer = NULL;
    }
    /* Retail passes buffer's register unwritten when the lookup hit an entry without a ref (0x3b0560 reads $s3 first). */
    width = frFontGetFileGlyphWidth(glyph->slot);
    ref = frFontAllocRasterRef(width, frFontGetFileGlyphHeight(glyph->slot), buffer, 1);
    ref->character = glyphIndex;
    ref->entry = entry;
    entry->references = ref;
    gFrFontManager.rasterCount++;
    return ref;
}
#undef frFontInitLine
// FUN_003B05C0
void frFontInitLine(FrFontLineLayout *line)
{
  line->x = 0;
  line->y = 0;
  line->spacing = 0;
  line->width = 0;
  line->depth = 0.0f;
  line->revealSpeed = 0xff;
  line->revealStep = 0x20;
  line->prev = NULL;
  line->next = NULL;
  line->line = line;
  line->glyphs = NULL;
  line->lastGlyph = NULL;
  line->glyphCount = 0;
  line->waitTag = 0;
  line->commandPending = 0;
  line->commandChanged = 0;
  line->waitFrames = 0;
  line->enabled = 0;
}
#undef frFontComputeGlyphMetrics
#undef frFontGetGlyphRaster
/* Glyph index: space (0x20) maps to 0x1f7; other ch < 0x80 map to ch - 0x20 (negative below 0x20, not
 * clamped). For ch >= 0x80, t = ch - 0x8080 and index = ((t & 0xff00) >> 1) + (t & 0x7f). A signed index
 * >= the slot font's glyphCount falls back to 0x147. frFontRasterDrawGlyph reads x in 1/16 and y in 1/8
 * pixel units; advance is in pixels. */
// FUN_003B0620
FrFontGlyphData* frFontCreateGlyphNode(u16 character,u8 fontSlot,u8 palette,u8 effect)
{
  FrFontGlyphData *glyph;
  u16 ch;
  s32 glyphIndex;
  s32 encodedIndex;
  s32 shiftedIndex;
  u16 glyphCount;
  FrFontSlot *slot;
  s8 hit;
  s32 value;

  glyph = (FrFontGlyphData *)fmGslContPopNode(gFrFontManager.glyphPool);
  gFrFontManager.glyphCount += 1;
  if (glyph == NULL) {
    K_Abort("FONT SYS : Text buffer overflow error.\n", "frFont.c", 0x743);
  }
  glyph->character = character;
  glyph->slot = fontSlot;
  glyph->x = 0;
  glyph->y = 0;
  glyph->advance = 0;
  glyph->palette = palette;
  glyph->color = -0x100;
  glyph->effect = effect;
  glyph->flags = gFrFontGlyphFlags;
  glyph->frame = 0;
  glyph->raster = 0;
  glyph->skipRasterRelease = 0;
  glyph->previous = 0;
  glyph->next = 0;
  ch = glyph->character;
  if (ch < 0x80) {
    if (ch == 0x20) {
      glyphIndex = 0x1F7;
    } else {
      glyphIndex = ch - 0x20;
    }
  } else {
    encodedIndex = ch - 0x8000;
    shiftedIndex = encodedIndex - 0x80;
    glyphIndex = ((shiftedIndex & 0xFF00) >> 1) + (shiftedIndex & 0x7F);
  }
  slot = &gFrFontManager.slots[fontSlot & 0xFF];
  glyphCount = slot->font_data->glyphCount;
  if (glyphCount <= glyphIndex) {
    glyphIndex = 0x147;
  }
  glyph->raster = frFontGetGlyphRaster(glyph, glyphIndex);
  frFontComputeGlyphMetrics(glyph, glyphIndex);
  if ((glyph->flags & 0x10) != 0) {
    hit = 0;
    switch (glyphIndex + 0x20) {
    case 0x51:
    case 0x67:
    case 0x6A:
    case 0x70:
    case 0x71:
    case 0x79:
      hit = 1;
      break;
    default:
      break;
    }
    if ((s8)hit == 0) {
      value = 0;
    } else {
      value = 0x10;
    }
    glyph->y = (s8)value;
  } else {
    glyph->y = 0;
  }
  return glyph;
}
#undef frFontKerningOffset
/* Kerning for a glyph after the previous one: 3 pixels after T, 2 after Y for a lowercase vowel in font slots 0 /
 * 1, scaled by gFrFontWidthScale. */
// FUN_003B0840
int frFontKerningOffset(FrFontGlyphData *glyph)
{
  FrFontGlyphData *prev;
  u16 ch;
  int kerning;
  int scale;

  prev = glyph->previous;
  kerning = 0;
  if ((glyph->slot == 0 || glyph->slot == 1) && prev != NULL) {
    switch (glyph->character) {
    case 0x61:
    case 0x65:
    case 0x6f:
    case 0x75:
    case 0x80c1:
    case 0x80c5:
    case 0x80cf:
    case 0x80d5:
      ch = prev->character;
      if (ch == 0x54 || ch == 0x80b4) {
        kerning = 3;
        scale = gFrFontWidthScale;
        if (scale > 0) {
          scale = scale * 3;
          kerning = scale >> 7;
          if (scale < 0) {
            kerning = (scale + 0x7f) >> 7;
          }
        }
      }
      if (ch == 0x59 || ch == 0x80b9) {
        kerning = 2;
        scale = gFrFontWidthScale;
        if (scale > 0) {
          scale = scale * 2;
          kerning = scale >> 7;
          if (scale < 0) {
            kerning = (scale + 0x7f) >> 7;
          }
        }
      }
      break;
    default:
      break;
    }
  }
  return kerning;
}
/* measured: frFontCreateTextList nd 12 -> 0; evaluate the trail-byte load before
 * shifting the lead byte to assemble the encoded glyph. */
#pragma push
#pragma opt_propagation off
/* Raw NUL-terminated text: each byte >= 0x80 takes a trail byte. Kerning, no tag dispatch or wrapping. For tags see frFontBuildText. */
// FUN_003B0970
FrFontLineLayout* frFontCreateTextList(const char* text, int slot, int palette, int effect, FrFontLineLayout* line)
{
    u32 length = 0;
    u32 textIndex;
    FrFontGlyphData* glyph;
    FrFontGlyphData* tail;
    u8 textStyle;
    u8 textPalette;

    if ((s8)slot >= 0) {
        gFrFontCurrentSlot = slot;
    }
    if (gFrFontManager.slots[gFrFontCurrentSlot].glyphData == NULL) {
        return NULL;
    }
    if (text != NULL) {
        length = strlen(text);
    }
    if (line == NULL) {
        line = fmGslContPopNode(gFrFontManager.linePool);
        gFrFontManager.lineCount++;
        if (line == NULL) {
            K_Assert("frFont.c", 0x7da);
        }
        frFontInitLine(line);
    }
    glyph = NULL;
    tail = line->lastGlyph;
    textIndex = 0;
    textStyle = effect;
    textPalette = palette;
    for (; textIndex < length; textIndex++) {
        u16 character = (u8)text[textIndex];
        s32 kerning;

        if (character >= 0x80) {
            u8 trail;
            u32 lead;

            textIndex++;
            trail = (u8)text[textIndex];
            lead = character << 8;
            character = (u16)(lead | trail);
        }
        glyph = frFontCreateGlyphNode(character, gFrFontCurrentSlot, textPalette, textStyle);
        if (tail == NULL) {
            line->glyphs = glyph;
        } else {
            tail->next = glyph;
        }
        if (glyph == NULL) {
            K_Assert("frFont.c", 0x7ef);
        }
        glyph->previous = tail;
        tail = glyph;
        line->width += glyph->advance;
        line->glyphCount++;
        kerning = frFontKerningOffset(glyph);
        if (kerning != 0) {
            FrFontGlyphData* previous = glyph->previous;

            if (previous != NULL) {
                previous->advance -= kerning;
            }
            line->width -= kerning;
        }
    }
    if (glyph != NULL) {
        line->lastGlyph = glyph;
        line->glyphWidth = glyph->width;
        line->glyphHeight = glyph->height;
    }
    return line;
}
#pragma pop
#undef frFontSetListMode
// FUN_003B0BB0
void frFontSetListMode(FrFontLineLayout* line, u8 revealSpeed)
{
    if (line == NULL) {
        K_Assert("frFont.c", 0x818);
    }
    for (; line != NULL; line = line->prev) {
        line->revealSpeed = revealSpeed;
    }
}
#undef frFontSetListRevealStep
// Provisional name: role read from the body and callers (Sets the reveal step of a line (previous glyph's alpha needed before ...), no retail string names it
// FUN_003B0C20
void frFontSetListRevealStep(FrFontLineLayout* line, u16 nodeId)
{
    if (line == NULL) {
        K_Assert("frFont.c", 0x82c);
    }
    line->revealStep = nodeId;
}
#undef frFontEnableList
// FUN_003B0C70

void frFontEnableList(FrFontLineLayout *node)
{
  FrFontLineLayout *iter;

  node->enabled = 1;
  iter = node;
  if (node == NULL) {
    K_Assert("frFont.c", 0x818);
  }
  for (; iter != NULL; iter = iter->prev) {
    iter->revealSpeed = 0xff;
  }
}
#undef frFontSetListSlot
// FUN_003B0CE0
void frFontSetListSlot(FrFontLineLayout* line, u8 slot)
{
    FrFontGlyphData* glyph;

    if (line == NULL) {
        K_Assert("frFont.c", 0x877);
    }
    for (; line != NULL; line = line->prev) {
        for (glyph = line->glyphs; glyph != NULL; glyph = glyph->next) {
            glyph->slot = slot;
        }
    }
}
#undef frFontSetLinePosition
// FUN_003B0D70
void frFontSetLinePosition(FrFontLineLayout* line, s32 x, s32 y)
{
    if (line == NULL) {
        K_Assert("frFont.c", 0x88c);
    }
    line->x = x;
    line->y = y;
}





/* Both functions are rotated loops (`b test; body; test: bnez ...`); the loop test at +0x34 /
 * +0x34 was split off as a separate function by the Ghidra boundary pass. */
// FUN_003B0DD0 frFontSetListPalette
void frFontSetListPalette(FrFontLineLayout *line, u8 palette)
{
  for (; line != NULL; line = line->prev) {
    FrFontGlyphData *glyph;
    for (glyph = line->glyphs; glyph != NULL; glyph = glyph->next) {
      glyph->palette = palette;
    }
  }
}

// FUN_003B0E20 frFontSetListColor
void frFontSetListColor(FrFontLineLayout *line, u32 color)
{
  for (; line != NULL; line = line->prev) {
    FrFontGlyphData *glyph;
    for (glyph = line->glyphs; glyph != NULL; glyph = glyph->next) {
      glyph->color = (s32)color;
    }
  }
}
#undef frFontSetFlagBits
// FUN_003B0E70
u16 frFontSetFlagBits(s16 bits)
{
    u16 previousFlags;

    previousFlags = gFrFontGlyphFlags;
    gFrFontGlyphFlags = gFrFontGlyphFlags | bits;
    return previousFlags;
}
#undef frFontClearFlagBits
// FUN_003B0E90
u16 frFontClearFlagBits(u16 bits)
{
    u16 previousFlags;
    long mask;

    previousFlags = gFrFontGlyphFlags;
    mask = (s16)~bits;
    gFrFontGlyphFlags = gFrFontGlyphFlags & mask;
    return previousFlags;
}
// Retail hoists the loop-invariant mask/type constants here; without
// opt_loop_invariants this function measures nd102 at 136B instead of nd1 at 140B.
#pragma push
#pragma opt_loop_invariants on
/* Walk lines via prev. For each FRFONT_EFFECT_FADE_OUT glyph whose color low byte is nonzero, lower that byte by 8
 * with a floor of zero and add 16 to y. Return 1 if any changed, including the step to zero, else 0. */
// FUN_003B0EC0
u32 frFontFadeNodes(FrFontLineLayout* line)
{
  u32 result = 0;
  u32 mask = ~0xff;
  u32 changed = 1;
  u32 type = FRFONT_EFFECT_FADE_OUT;

  while (line != NULL) {
    FrFontGlyphData* fadeNode = line->glyphs;

    while (fadeNode != NULL) {
      if (fadeNode->effect == type) {
        u32 word = fadeNode->color;
        u32 fade = word & 0xff;
        u32 merged;

        if (fade != 0) {
          fade -= 8;
          if ((s32)fade < 0) {
            fade = 0;
          }
          merged = word & mask;
          merged |= fade;
          fadeNode->color = merged;
          fadeNode->y += 0x10;
          result = changed;
        }
      }
      fadeNode = fadeNode->next;
    }
    line = line->prev;
  }
  return result;
}
#pragma opt_loop_invariants off
#pragma pop
/* Reveal step of one glyph: decides whether it may start fading in (previous glyph's alpha, wait tags of the
 * previous line), raises its alpha by the line's reveal speed and returns the vertical offset of the shake effect. */
// FUN_003B0F50
int frFontStepNodeIntensity(FrFontLineLayout* line, FrFontGlyphData* glyph, u8 step, u8 speed)
{
    s32 offset = 0;
    u8 canFade = 0;
    u8 alpha = 255;
    u8 previousEffect = 0;
    s32 clearPending = 1;
    FrFontGlyphData* previous;
    FrFontLineLayout* previousLine;
    s32* color;
    s32 frame;

    previous = glyph->previous;
    if (previous == NULL) {
        previousLine = line->prev;
        if (previousLine != NULL) {
            previous = previousLine->lastGlyph;
            if (previous != NULL) {
                alpha = previous->color;
                previousEffect = previous->effect;
            }
        }
    } else {
        alpha = previous->color;
    }

    if (step > 0 && glyph->character < 0x80) {
        step += 20;
    }
    color = &glyph->color;
    if (previousEffect == FRFONT_EFFECT_NONE || previousEffect == glyph->effect) {
        if (alpha >= step) {
            canFade = 1;
        }
    } else if (alpha == 255) {
        canFade = 1;
    }

    previousLine = line->prev;
    if (previousLine != NULL && line->glyphs == glyph && line->enabled == 0) {
        s32 remaining;
        switch (previousLine->waitTag) {
        case FRFONT_WAIT_FRAMES:
            remaining = previousLine->waitFrames;
            if (remaining > 0) {
                canFade = 0;
                if (alpha == 255) {
                    previousLine->waitFrames = remaining - 1;
                }
            }
            break;
        case FRFONT_WAIT_VOICE_THEN_FRAMES:
            remaining = previousLine->waitFrames;
            if (remaining != -1) {
                if (remaining > 0) {
                    canFade = 0;
                    previousLine->waitFrames = remaining - 1;
                }
            } else if (H_Snd_IsChannelPlaying(HSND_CHANNEL_VOICE) != 0) {
                canFade = 0;
            }
            break;
        case FRFONT_WAIT_AUTO_VOICE:
            remaining = previousLine->waitFrames;
            if (remaining != -1) {
                if (remaining > 0) {
                    canFade = 0;
                    previousLine->waitFrames = remaining - 1;
                }
            } else if (H_Snd_IsChannelPlaying(HSND_CHANNEL_VOICE) != 0) {
                canFade = 0;
            }
            break;
        }
    }
    if (line->commandPending == FRFONT_PENDING_MARK && (u8)line->lastGlyph->color == 255) {
        if (line->commandChanged == 0 && line->waitFrames > 0) {
            if (line->waitFrames == 65535) {
                if (dds3ShouldKeepPendingFontMark() != 0) {
                    clearPending = 0;
                }
            } else {
                clearPending = 0;
            }
        }
        if (clearPending != 0) {
            line->commandPending = 0;
        }
    }
    if (canFade) {
        s32 delta;
        u8 increment;
        u32 current;
        const u32 maxAlpha = 255;
        u32 lowAlpha;
        u32 capacity;

        if (speed < 255) {
            delta = (s32)((f32)(speed << 5) / (f32)(glyph->advance + line->spacing));
        } else {
            delta = 255;
        }
        if (delta > 255) {
            delta = 255;
        } else {
            delta = (u8)delta;
        }
        increment = delta;
        current = *color;
        lowAlpha = (u8)current;
        capacity = maxAlpha - lowAlpha;
        if (capacity >= increment) {
            *color = current + increment;
        } else {
            *color = (current & 0xffffff00) | maxAlpha;
        }
    }

    frame = glyph->frame;
    if ((u8)*color < 255) {
        switch (glyph->effect) {
        case FRFONT_EFFECT_SHAKE:
            offset = -(((frame * 2) % 5 - 2) * 16);
            break;
        }
    }

    return offset;
}

#undef frFontDrawList
#undef frFontDrawListMode
#undef frFontDrawListEx
// FUN_003B1300
s32 frFontDrawList(FrFontLineLayout* list)
{
    return frFontDrawListMode(list, 0);
}

// FUN_003B1330
s32 frFontDrawListMode(FrFontLineLayout* list, u32 mode)
{
    return frFontDrawListEx(list, mode, gFrFontDrawListUnusedArg);
}
#undef frFontDrawListEx
/* measured: frFontDrawListEx nd 461 -> 0; keep render and loop invariants
 * in the same live ranges as the retail glyph walk. */
#pragma push
#pragma opt_loop_invariants on
/* Draw a text list node by node, advancing the reveal intensity of each glyph (frFontStepNodeIntensity) and playing
 * the voice-wait state; returns when the list is done. */
// FUN_003B1360
int frFontDrawListEx(FrFontLineLayout* line, u32 mode, u32 unused)
{
    FrFontGlyphData* glyph;
    s32 count = 0;
    s32 x, y;
    s32 ready = 1;
    s8 spacing;
    s8 instant;
    f32 depth;

    if ((gFrFontGlyphFlags & FRFONT_GLYPH_KEEP_RENDER_STATE) == 0) {
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, ready);
        RwRenderStateSet(rwRENDERSTATESHADEMODE, rwSHADEMODEGOURAUD);
        RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, rwFILTERLINEAR);
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, ready);
        RwRenderStateSet(rwRENDERSTATESRCBLEND, rwBLENDSRCALPHA);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, rwBLENDINVSRCALPHA);
        RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, 4);
        RwRenderStateSet(rwRENDERSTATEFOGENABLE, NULL);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)GS_ALPHA_BLEND_NORMAL);
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)GS_TEST_ALPHA_GREATER_ZERO_FB_ONLY_DEPTH_GEQUAL);
    }
    if (line == NULL) {
        return 0;
    }
    line = line->line;
    instant = mode;
    while (line != NULL) {
        x = line->x;
        y = line->y;
        spacing = line->spacing;
        for (glyph = line->glyphs; glyph != NULL; glyph = glyph->next) {
            s32 offset;
            s32 xFixed;
            s32 yFixed;
            u8 palette, width, height;
            if (instant == 0) {
                offset = frFontStepNodeIntensity(line, glyph, (u8)line->revealStep, line->revealSpeed);
            } else {
                offset = 0;
            }
            xFixed = offset + (x + glyph->x);
            yFixed = y + glyph->y;
            palette = glyph->palette;
            width = glyph->width;
            height = glyph->height;
            depth = line->depth;
            frFontRasterDrawGlyph(xFixed, yFixed, depth, glyph, palette, width, height, glyph->color);
            if ((u8)glyph->color != 0) {
                glyph->frame++;
            }
            if ((u8)glyph->color < 255U) {
                ready = 0;
            }
            x += (glyph->advance + spacing) << 4;
        }
        if (line->next == NULL && line->enabled == 0) {
            s32 delay;
            switch (line->waitTag) {
            case FRFONT_WAIT_FRAMES:
                if (ready != 0) {
                    delay = line->waitFrames;
                    if (delay > 0) {
                        line->waitFrames = delay - 1;
                        ready = 0;
                    }
                }
                break;
            case FRFONT_WAIT_VOICE_THEN_FRAMES:
                if (H_Snd_IsChannelPlaying(HSND_CHANNEL_VOICE) != 0) {
                    ready = 0;
                } else {
                    delay = line->waitFrames;
                    if (delay != -1 && delay > 0) {
                        line->waitFrames = delay - 1;
                        ready = 0;
                    }
                }
                break;
            case FRFONT_WAIT_AUTO_FRAMES:
                delay = line->waitFrames;
                if (delay != -1 && delay > 0) {
                    line->waitFrames = delay - 1;
                    ready = 0;
                }
                break;
            case FRFONT_WAIT_AUTO_VOICE:
                if (H_Snd_IsChannelPlaying(HSND_CHANNEL_VOICE) != 0) {
                    ready = 0;
                } else {
                    delay = line->waitFrames;
                    if (delay != -1 && delay > 0) {
                        line->waitFrames = delay - 1;
                        ready = 0;
                    }
                }
                break;
            }
        }
        count += line->glyphCount;
        line = line->next;
    }
    if (gFrFontPauseFrames > 0) {
        gFrFontPauseFrames--;
        return 0;
    }
    if ((s8)ready == 0) {
        count = 0;
    }
    return count;
}
#pragma pop

#undef frFontListIsFinished
/* Returns the glyph count of a list once its text and pending wait tags are finished, 0 while a wait or the voice
 * channel is still running. */
// FUN_003B1710
s32 frFontListIsFinished(FrFontLineLayout* line)
{
    s8 complete = 1;
    s32 count = 0;

    if (line == NULL) {
        return 0;
    }
    for (line = line->line; line != NULL; line = line->next) {
        if (line->next == NULL && line->enabled == 0) {
            switch (line->waitTag) {
            case FRFONT_WAIT_FRAMES:
                if (complete && line->waitFrames > 0) {
                    complete = 0;
                }
                break;
            case FRFONT_WAIT_VOICE_THEN_FRAMES:
                if (H_Snd_IsChannelPlaying(HSND_CHANNEL_VOICE) != 0) {
                    complete = 0;
                } else {
                    s32 value = line->waitFrames;

                    if (value != -1 && value > 0) {
                        complete = 0;
                    }
                }
                break;
            case FRFONT_WAIT_AUTO_FRAMES:
            {
                s32 value = line->waitFrames;

                if (value != -1 && value > 0) {
                    line->waitFrames = value - 1;
                    complete = 0;
                }
                break;
            }
            case FRFONT_WAIT_AUTO_VOICE:
                if (H_Snd_IsChannelPlaying(HSND_CHANNEL_VOICE) != 0) {
                    complete = 0;
                } else {
                    s32 value = line->waitFrames;

                    if (value != -1 && value > 0) {
                        complete = 0;
                    }
                }
                break;
            }
        }
        count += line->glyphCount;
    }
    if (complete == 0) {
        count = 0;
    }
    return count;
}

#undef frFontUpdateFontManTask
// FUN_003B18C0
void* frFontUpdateFontManTask(KwlnTask* task)
{
    u32 index;
    FrFontLineLayout **heads;
    FrFontLineLayout **entry;

    index = dds3GetFontReleaseListIndex() & 0xff;
    heads = gFrFontManager.lineHeads;
    entry = &heads[index];
    *entry = frFontListRelease(*entry);
    frFontRasterEvictExpired();
    return NULL;
}

#undef frFontAppendList
#undef frFontLoadSystemSlot
/* Links `secondList` after `firstList` (line links); `moveAfter == 1` also places the appended line right after the previous
 * line at the same y. */
// FUN_003B1920
FrFontLineLayout *frFontAppendList(FrFontLineLayout *firstList,
                                   FrFontLineLayout *secondList,int moveAfter)
{
    FrFontLineLayout* destination;
    FrFontLineLayout* source;

    if (firstList == NULL)
    {
        return secondList;
    }
    if (secondList == NULL)
    {
        return firstList;
    }
    destination = firstList;
    source = secondList;
    destination->next = source->line;
    source->line->prev = destination;
    source->line = destination->line;
    if (moveAfter == 1)
    {
        source->x = destination->x + destination->width * 0x10;
        source->y = destination->y;
    }
    return secondList;
}

#undef frFontSlotLoad
// FUN_003B19A0
void frFontLoadSystemSlot(u32 fontDataAddress)
{
  frFontSlotLoad(8, (s32)fontDataAddress, 0);
}
#undef frFontNodeWidth
// FUN_003B19D0

int frFontNodeWidth(FrFontLineLayout *node)
{
  int total = 0;
  FrFontGlyphData *glyph;

  for (glyph = node->glyphs; glyph != NULL; glyph = glyph->next) {
    total += glyph->advance;
    total += node->spacing;
  }
  return total;
}
#undef frFontGetFileGlyphWidth
// Provisional name: role read from the body and callers (Returns the glyph bitmap width stored in a loaded font file), no retail string names it, never executed in the 96 traced runs
// FUN_003B1A10


u32 frFontGetFileGlyphWidth(u32 glyphIndex)
{
    FrFontFileHeader* metrics = gFrFontManager.slots[glyphIndex & 0xff].font_data;

    return metrics->width;
}
#undef frFontGetFileGlyphHeight
// Provisional name: role read from the body and callers (Returns the glyph bitmap height stored in a loaded font file), no retail string names it, never executed in the 96 traced runs
// FUN_003B1A40


u32 frFontGetFileGlyphHeight(u32 glyphIndex)
{
    FrFontFileHeader* metrics = gFrFontManager.slots[glyphIndex & 0xff].font_data;

    return metrics->height;
}
#undef frFontResetLineSpacing
// FUN_003B1A70


void frFontResetLineSpacing(void)



{

  gFrFontLineSpacing = 0x19;

  return;

}
#undef frFontSetLineSpacing
// FUN_003B1A80
void frFontSetLineSpacing(s32 pending)
{
    gFrFontLineSpacing = pending;
}
#undef frFontCountRuns
/* Removing this loses frFontCountRuns (MATCH nd0 -> MISMATCH nd45) - measured W161. */
#pragma opt_loop_invariants on
/* Count nodes along the list head's next chain, not distinct y positions. The inner scan does not advance the
 * outer iterator. Return zero for a null or empty list. */
// FUN_003B1A90
int frFontCountRuns(FrFontLineLayout *line)
{
  int rowCount;
  FrFontLineLayout *scan;

  rowCount = 0;
  if (line == NULL) {
    return rowCount;
  }
  line = line->line;
  for (; line != NULL; line = line->next) {
    int limitY;
    scan = line;
    limitY = line->y;
    limitY = limitY + 100;
    while (scan != NULL) {
      if (scan->y >= limitY) {
        break;
      }
      scan = scan->next;
    }
    rowCount = rowCount + 1;
  }

  return rowCount;
}
#pragma opt_loop_invariants reset
#undef frFontListRowWidth
/* Starting at the zero-based node, sum advances plus spacing until y reaches the starting y + 100. Return
 * sixteenths of a pixel; a missing index uses the last node's width, or zero on an empty list. */
// FUN_003B1B00
int frFontListRowWidth(int row, FrFontLineLayout *line)
{
  int lineWidth;
  FrFontLineLayout *scan;
  int rowWidth;
  int rowIndex;
  FrFontGlyphData *glyph;
  int limitY;

  rowWidth = 0;
  rowIndex = 0;
  if (line == NULL) {
    return 0;
  } else {
    for (line = line->line; line != NULL; line = line->next) {
      rowWidth = 0;
      scan = line;
      limitY = line->y + 100;
      while (scan != NULL) {
        if (scan->y >= limitY) {
          break;
        }
        lineWidth = 0;
        glyph = scan->glyphs;
        while (glyph != NULL) {
          lineWidth = lineWidth + glyph->advance;
          lineWidth = lineWidth + (int)scan->spacing;
          glyph = glyph->next;
        }
        rowWidth = rowWidth + lineWidth;
        scan = scan->next;
      }
      {
        int prevRow = rowIndex;
        rowIndex = rowIndex + 1;
        if (prevRow == row) {
          break;
        }
      }
    }
    rowWidth = rowWidth << 4;
  }
  return rowWidth;
}
#undef frFontListRowPosition
/* Removing this loses frFontListRowPosition (MATCH nd0 -> MISMATCH nd57) - measured W161. */
#pragma opt_loop_invariants on
/* Write x and y of the zero-based layout node to two output words. An out-of-range index leaves the last node's
 * position; a null or empty list leaves both words untouched. */
// FUN_003B1BC0
void frFontListRowPosition(u32 *outPosition, int row, FrFontLineLayout *line)
{
  FrFontLineLayout *scan;
  int rowIndex;

  rowIndex = 0;
  if (line == NULL) {
    return;
  }
  line = line->line;
  for (; line != NULL; line = line->next) {
    int limitY;
    scan = line;
    *outPosition = (u32)line->x;
    outPosition[1] = (u32)line->y;
    limitY = line->y;
    limitY = limitY + 100;
    while (scan != NULL) {
      if (scan->y >= limitY) {
        break;
      }
      scan = scan->next;
    }
    {
      int prevRow;
      prevRow = rowIndex;
      rowIndex = rowIndex + 1;
      if (prevRow == row) {
        return;
      }
    }
  }

  return;
}
#pragma opt_loop_invariants reset
#undef frFontMoveListTo
// Provisional name: the name equals the Persona 4 twin's (P4 0x00272950) and its verb is the P4 authors' wording, no P3 string or table names this step, the body shows: Moves a whole font list so that its first line is at (x, y)
// FUN_003B1C40


void frFontMoveListTo(int x, int y, FrFontLineLayout *line)
{
  int dx;
  int dy;

  if (line == NULL) {
    return;
  }
  line = line->line;
  dx = x - line->x;
  dy = y - line->y;
  for (; line != NULL; line = line->next) {
    line->x = line->x + dx;
    line->y = line->y + dy;
  }

  return;
}
#undef frFontListCenterRows
/* Shift the first run to y and apply the same vertical shift throughout. Group consecutive runs until one reaches
 * the group's initial y + 100. Place each group's first x at x - (width / 2) * 16, dividing in whole pixels. A
 * non-NULL list must have a first run. */
// FUN_003B1C90
void frFontListCenterRows(int x, int y, FrFontLineLayout *line)
{
  int yDelta;
  FrFontLineLayout *scan;
  int totalWidth;
  FrFontGlyphData *glyph;
  int firstY;
  int limit;
  int secondLimit;
  int lineWidth;
  int xDelta;
  int halfWidth;
  int scaledHalfWidth;

  if (line == NULL) {
    return;
  }

  line = line->line;
  yDelta = y - line->y;
  while (line != NULL) {
    totalWidth = 0;
    scan = line;
    firstY = line->y;
    limit = firstY + 100;

    while (scan != NULL) {
      if (scan->y >= limit) {
        break;
      }
      lineWidth = 0;
      glyph = scan->glyphs;
      while (glyph != NULL) {
        lineWidth += glyph->advance;
        lineWidth += scan->spacing;
        glyph = glyph->next;
      }
      totalWidth += lineWidth;
      scan = scan->next;
    }

    xDelta = x - line->x;
    halfWidth = totalWidth / 2;
    scaledHalfWidth = halfWidth * 0x10;
    secondLimit = firstY + 100;
    while (line != NULL) {
      if (line->y >= secondLimit) {
        break;
      }
      line->x += xDelta;
      line->x -= scaledHalfWidth;
      line->y += yDelta;
      line = line->next;
    }
  }
}
/* Both text appenders clear three bytes before parsing the first character:
 * 003b1dd0 and 003b204c guard identical inlined byte loops. */
static inline void frFontInitGlyphBuffer(char* bytes)
{
    s32 remaining = 3;

    if (bytes != NULL) {
        do {
            *bytes++ = 0;
        } while (--remaining);
    }
}

#undef frFontLayoutSlotText
/* measured: frFontLayoutSlotText nd 29 -> 0 with lifetimes enabled for the inlined glyph buffer. */
#pragma push
#pragma opt_lifetimes on
/* Lay out an encoded string in a font slot: create the text list and glyph buffer and append the runs. */
// FUN_003B1D90
void frFontLayoutSlotText(u32 slotIndex, ItfMesCmdCtx* ctx)
{
    const char* text;
    char encoded[4];
    s32 length;
    s32 i;
    s8 previousSlot;

    text = gFrFontTextSlots[(u8)slotIndex];

    frFontInitGlyphBuffer(encoded);
    if (text != NULL) {
        length = strlen(text);
        previousSlot = ctx->fontSlot;
        for (i = 0; i < length; i++) {
            s8 slot;
            FrFontLineLayout* line;
            s8 spacing;
            FrFontGlyphData* glyph;
            s32 width;

            encoded[0] = text[i];
            encoded[1] = 0;
            if ((u8)text[i] >= 0x80) {
                i++;
                encoded[1] = text[i];
            }
            slot = ctx->fontSlot;
            if (slot != previousSlot) {
                u8 revealSpeed;

                line = ctx->layout;
                if (line != NULL) {
                    if (line->glyphs != NULL) {
                        s8 palette = ctx->palette;
                        s8 effect = ctx->effect;
                        FrFontLineLayout* newLine = frFontCreateTextList(sFrFontEmptyText, 0, palette, effect, NULL);

                        line = newLine == NULL ? line : frFontAppendList(line, newLine, 1);
                        ctx->layout = line;
                    }
                } else {
                    s8 palette = ctx->palette;
                    s8 effect = ctx->effect;
                    FrFontLineLayout* newLine = frFontCreateTextList(sFrFontEmptyText, 0, palette, effect, NULL);

                    line = newLine == NULL ? line : frFontAppendList(line, newLine, 1);
                    ctx->layout = line;
                }
                revealSpeed = ctx->revealSpeed;
                line = ctx->layout;
                if (line == NULL) {
                    K_Assert("frFont.c", 0x818);
                }
                for (; line != NULL; line = line->prev) {
                    line->revealSpeed = revealSpeed;
                }
                previousSlot = slot;
            }
            {
                s8 palette = ctx->palette;
                s8 effect = ctx->effect;
                ctx->layout = frFontCreateTextList(encoded, slot, palette, effect, ctx->layout);
            }
            spacing = gFrFontDefaultSpacing;
            line = ctx->layout;
            if (line == NULL) {
                K_Assert("frFont.c", 0x848);
            }
            line->spacing = spacing;
            width = 0;
            for (glyph = line->glyphs; glyph != NULL; glyph = glyph->next) {
                width += glyph->advance;
                width += line->spacing;
            }
            line->width = width;
        }
    }
}
#pragma pop

#undef frFontLayoutText
/* measured: frFontLayoutText nd 29 -> 0 with lifetimes enabled for the inlined glyph buffer. */
#pragma push
#pragma opt_lifetimes on
/* Lay out an encoded string with the current font slot (same as frFontLayoutSlotText for the default slot). */
// FUN_003B2020
void frFontLayoutText(const char* text, ItfMesCmdCtx* ctx)
{
    char encoded[4];
    s32 length;
    s32 i;
    s8 previousSlot;

    frFontInitGlyphBuffer(encoded);
    if (text != NULL) {
        length = strlen(text);
        previousSlot = ctx->fontSlot;
        for (i = 0; i < length; i++) {
            s8 slot;
            FrFontLineLayout* line;
            s8 spacing;
            FrFontGlyphData* glyph;
            s32 width;

            encoded[0] = text[i];
            encoded[1] = 0;
            if ((u8)text[i] >= 0x80) {
                i++;
                encoded[1] = text[i];
            }
            slot = ctx->fontSlot;
            if (slot != previousSlot) {
                u8 revealSpeed;

                line = ctx->layout;
                if (line != NULL) {
                    if (line->glyphs != NULL) {
                        s8 palette = ctx->palette;
                        s8 effect = ctx->effect;
                        FrFontLineLayout* newLine = frFontCreateTextList(sFrFontEmptyText, 0, palette, effect, NULL);

                        line = newLine == NULL ? line : frFontAppendList(line, newLine, 1);
                        ctx->layout = line;
                    }
                } else {
                    s8 palette = ctx->palette;
                    s8 effect = ctx->effect;
                    FrFontLineLayout* newLine = frFontCreateTextList(sFrFontEmptyText, 0, palette, effect, NULL);

                    line = newLine == NULL ? line : frFontAppendList(line, newLine, 1);
                    ctx->layout = line;
                }
                revealSpeed = ctx->revealSpeed;
                line = ctx->layout;
                if (line == NULL) {
                    K_Assert("frFont.c", 0x818);
                }
                for (; line != NULL; line = line->prev) {
                    line->revealSpeed = revealSpeed;
                }
                previousSlot = slot;
            }
            {
                s8 palette = ctx->palette;
                s8 effect = ctx->effect;
                ctx->layout = frFontCreateTextList(encoded, slot, palette, effect, ctx->layout);
            }
            spacing = gFrFontDefaultSpacing;
            line = ctx->layout;
            if (line == NULL) {
                K_Assert("frFont.c", 0x848);
            }
            line->spacing = spacing;
            width = 0;
            for (glyph = line->glyphs; glyph != NULL; glyph = glyph->next) {
                width += glyph->advance;
                width += line->spacing;
            }
            line->width = width;
        }
    }
}
#pragma pop

#undef frFontFlushPendingLayout
/* Applies the tag context's pending new line (palette, effect, reveal speed and step) and pending position before
 * text is appended. */
// FUN_003B22A0
void frFontFlushPendingLayout(ItfMesCmdCtx* ctx)
{
    FrFontLineLayout* line;

    line = ctx->layout;
    if (line != NULL && line->glyphs == NULL) {
        ctx->newLinePending = 0;
    }
    if (ctx->newLinePending) {
        FrFontLineLayout* newLine;
        u8 revealSpeed;
        s16 extra;
        s8 palette = ctx->palette;
        s8 effect = ctx->effect;

        line = ctx->layout;
        newLine = frFontCreateTextList(sFrFontEmptyText, 0, palette, effect, NULL);
        line = newLine == NULL ? line : frFontAppendList(line, newLine, 1);
        ctx->layout = line;
        revealSpeed = ctx->revealSpeed;
        if (line == NULL) {
            K_Assert("frFont.c", 0x818);
        }
        while (line != NULL) {
            line->revealSpeed = revealSpeed;
            line = line->prev;
        }
        extra = ctx->revealStep;
        line = ctx->layout;
        if (line == NULL) {
            K_Assert("frFont.c", 0x82c);
        }
        line->revealStep = extra;
        ctx->newLinePending = 0;
    }
    if (ctx->newPositionPending) {
        s32 y = ctx->y;
        s32 x = ctx->x;

        line = ctx->layout;
        if (line == NULL) {
            K_Assert("frFont.c", 0x88c);
        }
        line->x = x;
        line->y = y;
        ctx->newPositionPending = 0;
    }
}
#undef frFontContextNewLine
// FUN_003B2400

void frFontContextNewLine(ItfMesCmdCtx* ctx)
{
  ctx->y += gFrFontLineSpacing * 8;
  ctx->newLinePending = 1;
  ctx->newPositionPending = 1;
}
// FUN_003B2430
FrFontLineLayout* frFontBuildText(FrFontDrawParams* params)
{
    s32 token;
    char encoded[4]; /* One or two encoded glyph bytes and a terminator. */

    /* Test the original prefix, not text + cursor. Tag slots 0 and 1 are null. The > 0x4c assertion misses
     * 0x4c itself, already beyond the 76 entries. */
    if ((params->text[0] & FRFONT_TAG_PREFIX_MASK) != 0xf0 && params->text[1] == 8) {
        params->cursor += 4;
    }
    gFrFontStateFlags &= ~0xff;
    gFrFontGlyphFlags = (s64)(s16)(gFrFontGlyphFlags | FRFONT_GLYPH_PROPORTIONAL) & ~FRFONT_GLYPH_FIXED_PITCH;

    while ((token = params->text[params->cursor++]) != 0) {
        if ((token & 0xf0) == 0xf0) {
            u32 command;
            s32 handled;
            s32 completed;

            token = (token << 8) | params->text[params->cursor++];
            command = (u8)token;
            if (command > 0x4cU) {
                K_Assert("frFont.c", 0xdf9);
            }
            if ((s32)command < 2) {
                K_Assert("frFont.c", 0xdfa);
            }
            handled = gFrFontTagHandlers[command](token, params);
            params->cursor += (((token & 0xf00) >> 8) - 1) * 2;
            if (handled != 0) {
                completed = 1;
            } else {
                if ((s8)params->newLinePending == 0) {
                    params->newLinePending = 1;
                }
                completed = 0;
            }
            if (completed != 0) {
                break;
            }
        } else if (token == '\n') {
            if ((gFrFontGlyphFlags & FRFONT_GLYPH_NEWLINE_CHARS) != 0) {
                params->y += gFrFontLineSpacing * 8;
                params->newLinePending = 1;
                params->newPositionPending = 1;
            }
        } else {
            FrFontLineLayout* line;
            FrFontGlyphData* glyph;
            s8 spacing;
            s32 width;
            u32 fixedScale;

            if (params->layout != NULL && params->layout->glyphs == NULL) {
                params->newLinePending = 0;
            }
            if ((s8)params->newLinePending != 0) {
                FrFontLineLayout* newLine;
                s16 flags;
                line = params->layout;
                newLine = frFontCreateTextList(sFrFontEmptyText, 0, (s8)params->palette, (s8)params->effect, NULL);
                {
                    FrFontLineLayout* updated;
                    if (newLine == NULL) {
                        updated = line;
                    } else {
                        updated = frFontAppendList(line, newLine, 1);
                    }
                    line = updated;
                    params->layout = line;
                }
                frFontSetListMode(line, params->revealSpeed);
                flags = params->revealStep;
                line = params->layout;
                if (line == NULL) {
                    K_Assert("frFont.c", 0x82c);
                }
                line->revealStep = flags;
                params->newLinePending = 0;
            }
            if ((s8)params->newPositionPending != 0) {
                s32 y = params->y;
                s32 x = params->x;
                line = params->layout;
                if (line == NULL) {
                    K_Assert("frFont.c", 0x88c);
                }
                line->x = x;
                line->y = y;
                params->newPositionPending = 0;
            }
            if (token < 0x80) {
                if (token == ' ') {
                    encoded[0] = (char)0x83;
                    encoded[1] = (char)0xf7;
                    encoded[2] = 0;
                } else {
                    encoded[0] = token;
                    encoded[1] = 0;
                }
                params->layout = frFontCreateTextList(encoded, (s8)params->fontSlot, (s8)params->palette, (s8)params->effect, params->layout);
            } else {
                s32 character = (token << 8) | params->text[params->cursor++];
                if (character < 0xc080) {
                    encoded[0] = (character & 0xff00) >> 8;
                    encoded[1] = character;
                    encoded[2] = 0;
                    params->layout = frFontCreateTextList(encoded, (s8)params->fontSlot, (s8)params->palette, (s8)params->effect, params->layout);
                } else {
                    character -= 0x4000;
                    encoded[0] = (character & 0xff00) >> 8;
                    encoded[1] = character;
                    encoded[2] = 0;
                    /* Manager slot 8 for layout; the spacing below instead uses params->fontSlot. */
                    params->layout = frFontCreateTextList(encoded, 8, (s8)params->palette, (s8)params->effect, params->layout);
                }
            }
            spacing = (-gFrFontSlotHeights[params->fontSlot] * 2) / 32;
            line = params->layout;
            if (line == NULL) {
                K_Assert("frFont.c", 0x848);
            }
            line->spacing = spacing;
            width = 0;
            for (glyph = line->glyphs; glyph != NULL; glyph = glyph->next) {
                width += glyph->advance;
                width += line->spacing;
            }
            line->width = width;
            fixedScale = params->width;
            line = params->layout;
            if (line == NULL) {
                K_Assert("frFont.c", 0x8a5);
            }
            line->depthBits = fixedScale >> 4;
        }
    }
    gFrFontGlyphFlags = (s64)(s16)(gFrFontGlyphFlags & ~FRFONT_GLYPH_PROPORTIONAL) | FRFONT_GLYPH_FIXED_PITCH;
    return params->layout;
}
#undef frFontBuildTextDefault
#undef frFontBuildTextEx
// Provisional name: role read from the body and callers (Builds a font list for a text with all default styles), no retail string names it
// FUN_003B2900


FrFontLineLayout* frFontBuildTextDefault(u32 x, u32 y, u8* text, FrFontLineLayout* layout)
{
  return frFontBuildTextEx(x, y, 0, 0, 0, 0, 0xff, text, layout);
}

// FUN_003B2940
FrFontLineLayout* frFontBuildTextSimple(u32 x, u32 y, u8 style, u8 palette, u8 effect, u8 intensity,
                           u8* text, FrFontLineLayout* list)
{
  return frFontBuildTextEx(x, y, 0, style, palette, effect, intensity, text, list);
}

#undef frFontBuildTextEx
#undef frFontBuildText
// FUN_003B2990
FrFontLineLayout* frFontBuildTextEx(u32 x, u32 y, s32 width, u8 fontSlot,
                  u8 palette, u8 effect, u8 revealSpeed, u8* text,
                  FrFontLineLayout* layout)
{
  FrFontDrawParams data;

  data.x = x;
  data.y = y;
  data.width = width << 4;
  data.fontSlot = fontSlot;
  data.palette = palette;
  data.effect = effect;
  data.revealSpeed = revealSpeed;
  data.text = text;
  data.layout = layout;
  data.cursor = 0;
  data.newLinePending = 1;
  data.newPositionPending = 1;
  data.revealStep = 0x20;
  return frFontBuildText(&data);
}
#undef frFontMaskFlags
// FUN_003B2A00
u32 frFontMaskFlags(u32 mask)
{
    return (u32)gFrFontStateFlags & mask;
}
#undef frFontSetTextSlot
// FUN_003B2A10
void frFontSetTextSlot(s32 index, const void* entry)
{
    gFrFontTextSlots[index] = entry;
}
#undef frFontRunTag
// FUN_003B2A30
u32 frFontRunTag(FrFontDrawParams* params, u32 requestedTag)
{
    s32 ch;
    s32 endOfText;

    /* The same original-prefix test. A matching requested tag dispatches directly by low byte, without
     * proving a non-null handler in range. */
    if ((params->text[0] & FRFONT_TAG_PREFIX_MASK) != 0xf0 && params->text[1] == 8) {
        params->cursor += 4;
    }
    gFrFontStateFlags &= ~0x3f;
    while ((ch = params->text[params->cursor++]) != 0) {
        if ((ch & 0xf0) == 0xf0) {
            s32 handlerResult = 0;
            u32 tag = (ch << 8) | params->text[params->cursor++];

            if (requestedTag != 0 && tag == requestedTag) {
                handlerResult = gFrFontTagHandlers[(u8)tag](tag, params);
            }
            /* The low nibble of the first tag byte counts the two-byte units. */
            params->cursor += (((s32)(tag & 0xf00) >> 8) - 1) * 2;
            if (handlerResult != 0) {
                endOfText = 1;
            } else {
                switch (tag) {
                case FRFONT_TAG_TOKEN(1, FRFONT_TAG_END_MESSAGE):
                case FRFONT_TAG_TOKEN(1, FRFONT_TAG_HIDE_LABEL):
                case FRFONT_TAG_TOKEN(1, FRFONT_TAG_END_MESSAGE_HIDE_LABEL):
                    endOfText = 1;
                    break;
                default:
                    endOfText = 0;
                    break;
                }
            }
            if (endOfText) {
                break;
            }
        } else if (ch != '\n' && ch >= 0x80) {
            params->cursor++;
        }
    }
    return 0;
}

#undef frFontRunTagInText
#undef frFontRunTag
// FUN_003B2BF0


s8 frFontRunTagInText(u8* text, FrFontLineLayout* unusedLayout, u32 tag)
{
  FrFontDrawParams data;

  data.x = 0;
  data.y = 0;
  data.width = 0;
  data.fontSlot = 0;
  data.palette = 0;
  data.effect = 0;
  data.revealSpeed = 0;
  data.text = text;
  data.layout = unusedLayout;
  data.cursor = 0;
  data.newLinePending = 1;
  data.newPositionPending = 1;
  data.revealStep = 0x20;
  return (s8)frFontRunTag(&data, tag);
}
