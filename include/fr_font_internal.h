#ifndef FR_FONT_INTERNAL_H
#define FR_FONT_INTERNAL_H

#include "Utils.h"
#include "fmGslCont.h"
#include "Kernel/Kwln/kwlnTask.h"

/* Cached glyph raster entry. The constructor allocates a 0x18-byte header followed by 0x21C-byte
 * entries; each entry ends with its 0x200-byte packed glyph bitmap. */
typedef struct FrFontRasterEntry FrFontRasterEntry;
struct FrFontRasterEntry {
  u32 flags;                 /* 0x00 bit 0: entry in use */
  u32 key;                   /* 0x04 glyph index */
  s16 palette;               /* 0x08 */
  s16 age;                   /* 0x0a */
  u8* bitmap;                 /* 0x0c points at pixels */
  struct FrFontRasterRef *references; /* 0x10 */
  struct RwRaster *texture;  /* 0x14 the 32x32 raster of the entry; the texture-raster render state takes it */
  FrFontRasterEntry *next;   /* 0x18 */
  u8 pixels[0x200];          /* 0x1c */
};

/* Raster cache of a font slot: the constructor allocates a 0x18-byte header followed
 * by 0x21C-byte entries. Two lists: entries in use and entries free for reuse. */
typedef struct FrFontRasterCache
{
  s32 count;                        /* 0x00 */
  FrFontRasterEntry *entries;       /* 0x04. First of the entry block */
  FrFontRasterEntry *activeHead;    /* 0x08 */
  FrFontRasterEntry *activeTail;    /* 0x0c */
  FrFontRasterEntry *freeHead;      /* 0x10 */
  FrFontRasterEntry *freeTail;      /* 0x14 */
} FrFontRasterCache;

/* Reference record linking a glyph node to its cached raster entry. */
typedef struct FrFontRasterRef {
  u16 character;             /* 0x00 */
  u8 pad_02[2];               /* 0x02 */
  u16 refCount;              /* 0x04 */
  u8 pad_06[2];               /* 0x06 */
  GslListNode *cacheNode;    /* 0x08 the texture-cell cache node of the raster; fmGslContCacheFreeCell takes it back when released */
  FrFontRasterEntry *entry;  /* 0x0c */
} FrFontRasterRef;

/* Glyph node of the font manager (0x2c bytes). */
typedef struct FrFontGlyphData {
  u16 character;   /* 0x00 */
  u16 frame;       /* 0x02 */
  s32 x;           /* 0x04 */
  s32 y;           /* 0x08 */
  s32 advance;     /* 0x0c */
  s32 color;       /* 0x10 */
  u8 palette;      /* 0x14 */
  u8 slot;         /* 0x15 */
  u8 effect;       /* 0x16 */
  u8 flags;        /* 0x17 */
  u8 width;        /* 0x18 glyph bitmap width */
  u8 height;       /* 0x19 glyph bitmap height */
  u8 pad1a[2];
  FrFontRasterRef *raster; /* 0x1c */
  u32 skipRasterRelease;       /* 0x20 */ // Provisional name: the word is always zero in the shipped code so the polarity (non-zero = skip the raster release) is inferred from the single reader
  struct FrFontGlyphData *previous; /* 0x24 */
  struct FrFontGlyphData *next;     /* 0x28 */
} FrFontGlyphData;

/* Layout glyph node view matching FrFontGlyphData's width and list link. */
typedef struct FrFontGlyphLayout {
  u8 pad0[0xc];                   /* 0x00 */
  int width;                      /* 0x0c */
  u8 pad10[0x18];                 /* 0x10 */
  struct FrFontGlyphLayout *next; /* 0x28 */
} FrFontGlyphLayout;

/* Line/box layout node of the font manager (0x44 bytes).  One object, four views in the tree's
 * history (FrFontNode/FrFontGlyph, and itfMesManager's ItfMesFontLine mirror, now retired); this is the one the font manager uses.
 *
 * The two links are both walked forward in retail, from different ends:
 *   0x24 - from a line back towards the head of its list.  frFontSetListMode (mode) and
 *          frFontEnableList (enabled/mode) start at the newest line and each step is a retail
 *          `lw 0x24`; frFontListRelease (0x003b0114) frees the chain the same way.
 *   0x28 - from the list anchor `line` (0x2c) towards the newest line.  The layout walkers
 *          frFontCountRuns/1b00/1bc0/1c40/1c90 all do `lw 0x2c` then step `lw 0x28`.
 * frFontAppendList links destination->next (0x28) to the newer head and head->prev (0x24) to
 * the older tail, so a setter called with the newest line follows `prev` back to the head. */
typedef struct FrFontLineLayout {
  u16 revealStep;                      /* 0x00 */ // Provisional name: step names a threshold the previous glyph alpha must reach before this glyph starts more than a step size
  u8 revealSpeed;                 /* 0x02 reveal speed: a glyph fades in by (speed << 5) / (advance + spacing) alpha per frame, 255 = at once
                                     (frFontStepNodeIntensity; frFontSetListMode stores it) */
  s8 spacing;                     /* 0x03 per-glyph spacing (FrFontNode called it line_height) */
  s32 x;                          /* 0x04 */
  s32 y;                          /* 0x08 */
  s32 width;                      /* 0x0c */
  u16 glyphWidth;                 /* 0x10 width of the glyph that opened the line */
  s16 glyphHeight;                /* 0x12 height of the glyph that opened the line (read with lh by itfMesManager) */
  union {
    f32 depth;                    /* 0x14 float view: frFontSetListDepth stores the depth here (retail `swc1`);
                                     frFontDrawListEx hands it to frFontRasterDrawGlyph, which subtracts it from the near screen z. */
    u32 depthBits;                /* 0x14 integer view: the layout builder frFontBuildText stores
                                     width>>4 here (retail `sw` at 0x003b2894). */
  };
  u32 glyphCount;                 /* 0x18 glyphs appended to the line */
  FrFontGlyphData *glyphs;        /* 0x1c first glyph */
  FrFontGlyphData *lastGlyph;     /* 0x20 glyph the next one is chained onto */
  struct FrFontLineLayout *prev;  /* 0x24 */
  struct FrFontLineLayout *next;  /* 0x28 */
  struct FrFontLineLayout *line;  /* 0x2c */
  u32 waitTag;               /* 0x30 caller that issued the text command */ // Provisional name: the old name said it is the caller that issued the command but every reader switches on the wait token so the name follows the readers
  s32 commandPending;             /* 0x34 pending text command */
  s32 commandChanged;             /* 0x38 a pending command was overridden */
  s32 waitFrames;               /* 0x3c value supplied by the text command */ // Provisional name: waitFrames is the common case and not the only one since 65535 is compared in the 0xf117 path and minus one means a voice end
  s32 enabled;                    /* 0x40 */
} FrFontLineLayout;

/* Header of a loaded font binary (.fnt / resource container). */
typedef struct FrFontFileHeader {
  u32 dataOffset;  /* 0x00 */
  u8 unused04[6];     /* 0x04 */
  u8 entryCount;   /* 0x0a */
  u8 unused0b[3];     /* 0x0b */
  u16 glyphCount;  /* 0x0e */
  u8 unused10[6];     /* 0x10 */
  u8 hasBlocks;    /* 0x16 */
} FrFontFileHeader;

/* Loaded font slot entry (0x20 bytes). */
typedef struct FrFontSlot {
  void *resource;   /* 0x00 */
  void *font_data;  /* 0x04 */
  s32 block0_size;  /* 0x08 */
  u32 block1_size;  /* 0x0c */
  void *block0;     /* 0x10 */
  void *block1;     /* 0x14 */
  u32 unused18; // 0x18. Only frFontSlotLoad stores the glyph offset table address here and frFontReleaseSlots zeroes it, nothing reads it
  void *glyphData;     /* 0x1c */ // Provisional name: the object is only known as the compressed bitmap data a decoder takes so glyph data is the role and not the file format
} FrFontSlot;

/* Global font manager state: 9 font slots, the glyph cache counters and pools, and allocations. */
typedef struct FrFontManagerData {
  FrFontSlot slots[9];  /* 0x000 */
  u32 rasterCount;      /* 0x120 */
  u32 glyphCount;       /* 0x124 */
  u32 lineCount;        /* 0x128 */
  GslPoolNode *glyphPool;    /* 0x12c */
  GslPoolNode *linePool;     /* 0x130 */
  u32 workMemory[2];    /* 0x134. Handles the shutdown (frFontTaskDestroy) hands to FUN_0035ac80 */
  u32 cacheSize;        /* 0x13c. Raster cache bytes per entry */
  u32 cacheShift;       /* 0x140. log2 of cacheSize */
  u32 cacheStride;      /* 0x144 */
  u32 cacheStrideShift; /* 0x148. log2 of cacheStride */
  u32 cacheBlock;       /* 0x14c. First argument of the raster cache set-up fmGslContCacheInit */
  u32 cacheRows;        /* 0x150. cacheSize / 64 */
  u8 pad_154[0x1c]; /* 0x154 */
  FrFontLineLayout *lineHeads[2]; /* 0x170 */
  u8 pad_178[0xc];  /* 0x178 */
  void *allocations[9]; /* 0x184 */
} FrFontManagerData;
typedef char FrFontManagerData_size_must_be_0x1a8[sizeof(FrFontManagerData) == 0x1a8 ? 1 : -1];
extern FrFontManagerData gFrFontManager; /* 0095acf0 */

/* Request record passed to frFontBuildText / frFontRunTag (0x20 bytes). */
typedef struct FrFontDrawParams {
  u32 x;          /* 0x00 */
  u32 y;          /* 0x04 */
  u32 width;      /* 0x08 */
  u8 fontSlot;    /* 0x0c font slot of the glyphs */
  u8 palette;     /* 0x0d */
  u8 effect;      /* 0x0e glyph effect */
  u8 revealSpeed; /* 0x0f reveal speed of the line (FrFontLineLayout.revealSpeed) */
  u8 *text;       /* 0x10 encoded text stream */
  FrFontLineLayout *layout; /* 0x14 line list built so far */
  u32 cursor;     /* 0x18 read position in text */
  u8 newLinePending;      /* 0x1c the next glyph starts a new font line (set by every tag that ran and by a line feed) */
  u8 newPositionPending;  /* 0x1d the next new line takes its x / y from this record (set by a line feed) */
  u16 revealStep;      /* 0x1e */ // Provisional name: the word is also a flag-like u16 in the draw parameters and step names a threshold more than a step size
} FrFontDrawParams;

extern const void* gFrFontTextSlots[32]; /* Text-command slots hold encoded text or a word token. */
void frFontSetTextSlot(s32 index, const void* entry);

FrFontLineLayout* frFontListRelease(FrFontLineLayout* line);
void frFontLoadSystemSlot(u32 fontDataAddress);
FrFontLineLayout* frFontBuildTextSimple(u32 x, u32 y, u8 style, u8 palette, u8 effect, u8 intensity,
                          u8* text, FrFontLineLayout* list);
FrFontRasterRef *frFontGetGlyphRaster(FrFontGlyphData *glyph, u32 glyphIndex);
/* Draws one text string with its tag layout; defined in _frFontEx.c. `text` is the encoded string handed to frFontCreateTextList. */
int frFontDrawText(s32 x, s32 y, f32 depth, u32 color, u32 palette, u32 fontSlot, const char* text, u32 alignFlags, u32 unused);
/* Draws one text string with an explicit glyph spacing; defined in _frFontEx.c. */
int frFontDrawTextSpaced(s32 x, s32 y, f32 depth, u32 color, u32 palette, u32 fontSlot, u8* text, u32 alignFlags, s32 spacing);
/* Height in pixels of a text line of the font slot (the index is narrowed to a byte); defined in _frFontEx.c. */
s32 frFontGetHeight(u32 index);

// Glyph-quad draw for one font record. Defined in frFontRaster.c, called from frFont.c.
u32 frFontRasterDrawGlyph(int xFixed, int yFixed, float depthBias, FrFontGlyphData *glyph, int palette, u32 width, u32 height, s32 colour);

/* The font manager task fmGslContBootInitMessageSystems (fmGslCont.c) starts: per-frame update and shutdown. */
void* frFontUpdateFontManTask(KwlnTask* task);
void frFontTaskDestroy(KwlnTask* task);

#endif

