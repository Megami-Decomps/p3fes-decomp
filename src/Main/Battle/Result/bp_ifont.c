#include "rw/rwcore.h"
#include "Kosaka/k_view.h"
#include "Kernel/Kwln/kwln.h"
#include "h_maestro.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Kosaka/k_assert.h"
#include "Main/Battle/Result/bp_ifont.h"
#include "Main/Battle/Panel/bp_tex.h"



/* Font resource returned by H_Maestro_GetCampFontSpritePack. */
typedef struct BpFontTexture
{
    u8 pad_00[0x0c];
    s32 width;                  /* 0x0c */
    s32 height;                 /* 0x10 */
} BpFontTexture;

typedef struct BpFontGlyph
{
    u8 pad_00[0x14];
    s32 texture;                /* 0x14. Index into BpFont::texture */
    u8 pad_18[0x3c];
    s32 left;                   /* 0x54 */
    s32 top;                    /* 0x58 */
    s32 right;                  /* 0x5c */
    s32 bottom;                 /* 0x60 */
    u8 pad_64[0x1c];
} BpFontGlyph;

typedef struct BpFont
{
    u8 pad_000[0x104];
    BpFontTexture* texture[32]; /* 0x104 */
    BpFontGlyph* glyph;         /* 0x184 */
} BpFont;

/* One 4-vertex sprite (0x100 bytes). */
typedef struct BpFontVertex
{
    u8 pad_00[8];
    f32 depth;                  /* 0x08 */
    u8 pad_0c[4];
    f32 u;                      /* 0x10 */
    f32 v;                      /* 0x14 */
    f32 invW;                   /* 0x18 */
    u8 pad_1c[4];
    f32 color[4];               /* 0x20 */
    u8 pad_30[0x10];
} BpFontVertex;

typedef struct BpFontQuad
{
    BpFontVertex vertex[4];
} BpFontQuad;

extern int sprintf(char* buffer, const char* format, ...);
extern u32 strlen(const char* string);


// FUN_00238980
void bpIFontSetNumber(void* glyphs, s32 capacity, u32 value, s32 style)
{
    BpFontQuad* quads;
    char digits[0x100];
    s32 i;
    s32 length;

    quads = glyphs;
    sprintf(digits, "%d", value);
    length = (s32)strlen(digits);
    K_ASSERT(capacity >= length, 0x25);
    for (i = 0; i < length; i++) {
        bpIFontSetDigitQuad(&quads[i], digits[length - 1 - i] - '0', style);
    }
}

/* Lay out a number's digit quads from an origin (left aligned).
 * Positions the digit quads of the number from origin with a 15 px advance using the glyph rects of
 * H_Maestro_GetCampFontSpritePack(font) (left aligned). */
// Provisional name: 'IFont' = the tree's existing prefix of the number-font quad helpers (bpIFontSetNumber); left-aligned layout with a 15 px advance
// FUN_00238a50
void bpIFontLayoutNumber(void* glyphs, s32 capacity, s32 value, s32 font, const float* origin)
{
    BpFontQuad* quads;
    float rect[4];
    char digits[0x100];
    BpFont* fontData;
    BpFontGlyph* character;
    s32 i;
    u32 length;

    quads = glyphs;
    fontData = H_Maestro_GetCampFontSpritePack(font);
    sprintf(digits, "%d", value);
    length = strlen(digits);
    K_ASSERT(capacity >= (s32)length, 0x38);
    for (i = 0; i < (s32)length; i++) {
        s32 index = length - 1 - i;
        character = fontData->glyph + (digits[index] - 0x25);
        rect[0] = origin[0] + (float)(index * 15);
        rect[1] = origin[1];
        rect[2] = (float)(character->right - character->left);
        rect[3] = (float)(character->bottom - character->top);
        bpTexSetQuadRect(&quads[i], rect);
    }
    for (; (s32)length < capacity; length++) {
        rect[0] = origin[0];
        rect[1] = origin[1];
        rect[2] = 0.0f;
        rect[3] = 0.0f;
        bpTexSetQuadRect(&quads[length], rect);
    }
}

/* Lay out a number's digit quads right aligned in a field of capacity digits.
 * As above with offset = (capacity - length) * 15 (right aligned in the field). */
// Provisional name: 'IFont' = the tree's existing prefix of the number-font quad helpers (bpIFontSetNumber); right alignment inside a field of capacity digits
// FUN_00238bf0
void bpIFontLayoutNumberRight(void* glyphs, s32 capacity, s32 value, s32 font, const float* origin)
{
    BpFontQuad* quads;
    float rect[4];
    char digits[0x100];
    BpFont* fontData;
    BpFontGlyph* character;
    s32 i;
    s32 length;
    s32 offset;
    float x;

    quads = glyphs;
    fontData = H_Maestro_GetCampFontSpritePack(font);
    sprintf(digits, "%d", value);
    length = (s32)strlen(digits);
    K_ASSERT(capacity >= length, 0x59);
    i = 0;
    offset = (capacity - length) * 15;
    for (; i < length; i++) {
        s32 index = length - 1 - i;
        character = fontData->glyph + (digits[index] - 0x25);
        x = origin[0] + (float)(index * 15);
        rect[0] = x + (float)offset;
        rect[1] = origin[1];
        rect[2] = (float)(character->right - character->left);
        rect[3] = (float)(character->bottom - character->top);
        bpTexSetQuadRect(&quads[i], rect);
    }
    for (; length < capacity; length++) {
        rect[0] = origin[0];
        rect[1] = origin[1];
        rect[2] = 0.0f;
        rect[3] = 0.0f;
        bpTexSetQuadRect(&quads[length], rect);
    }
}

/* Lay out a number's digit quads centred in a field of capacity digits.
 * As above centred (capacity * 15 / 2 - length * 15 / 2). */
// Provisional name: 'IFont' = the tree's existing prefix of the number-font quad helpers; centring inside a field of capacity digits
// FUN_00238dc0
void bpIFontLayoutNumberCentered(void* glyphs, s32 capacity, u32 value, s32 font, const float* origin)
{
    BpFontQuad* quads;
    float rect[4];
    char buffer[0x100];
    BpFont* fontData;
    BpFontGlyph* character;
    s32 i;
    u32 length;
    s32 leftOffset;
    s32 textOffset;

    quads = glyphs;
    fontData = H_Maestro_GetCampFontSpritePack(font);
    sprintf(buffer, "%d", value);
    length = strlen(buffer);
    K_ASSERT(capacity >= (s32)length, 0x7a);
    i = 0;
    leftOffset = capacity * 15 / 2;
    textOffset = (s32)length * 15 / 2;
    for (; i < (s32)length; i++) {
        s32 index = length - 1 - i;
        character = fontData->glyph + (buffer[index] - 0x25);
        rect[0] = (float)leftOffset + (origin[0] + (float)(index * 15)) - (float)textOffset;
        rect[1] = origin[1];
        rect[2] = (float)(character->right - character->left);
        rect[3] = (float)(character->bottom - character->top);
        bpTexSetQuadRect(&quads[i], rect);
    }
    for (; (s32)length < capacity; length++) {
        rect[0] = origin[0];
        rect[1] = origin[1];
        rect[2] = 0.0f;
        rect[3] = 0.0f;
        bpTexSetQuadRect(&quads[length], rect);
    }
}

/* Set the UVs of one digit quad from the font glyph table.
 * Sets one quad's UVs from the glyph (character + 0xb) of the font, texture size and camera reciprocalDepth. */
// Provisional name: sets one quad's UVs from glyph (character + 0xb) of the font; the +0xb glyph offset is unnamed
// FUN_00238fd0
void bpIFontSetDigitQuad(void* glyph, s32 character, s32 style)
{
    BpFontQuad* quad;
    RwCamera* camera;
    BpFont* fontData;
    BpFontGlyph* source;
    BpFontTexture* texture;
    float inverseScale;
    float x0;
    float y0;
    float x1;
    float y1;

    quad = glyph;
    camera = kwlnGetMainCamera();
    inverseScale = 1.0f / camera->nearPlane;
    fontData = H_Maestro_GetCampFontSpritePack(style);
    source = fontData->glyph + (character + 0xb);
    texture = fontData->texture[source->texture];
    x0 = (float)source->left / (float)texture->width;
    y0 = (float)source->top / (float)texture->height;
    x1 = (float)source->right / (float)texture->width;
    y1 = (float)source->bottom / (float)texture->height;
    quad->vertex[0].u = x0;
    quad->vertex[0].v = y0;
    quad->vertex[0].invW = inverseScale;
    quad->vertex[0].depth = RwIm2DGetNearScreenZ();
    quad->vertex[0].color[0] = 255.0f;
    quad->vertex[0].color[1] = 255.0f;
    quad->vertex[0].color[2] = 255.0f;
    quad->vertex[0].color[3] = 255.0f;
    quad->vertex[1].u = x1;
    quad->vertex[1].v = y0;
    quad->vertex[1].invW = inverseScale;
    quad->vertex[1].depth = RwIm2DGetNearScreenZ();
    quad->vertex[1].color[0] = 255.0f;
    quad->vertex[1].color[1] = 255.0f;
    quad->vertex[1].color[2] = 255.0f;
    quad->vertex[1].color[3] = 255.0f;
    quad->vertex[2].u = x1;
    quad->vertex[2].v = y1;
    quad->vertex[2].invW = inverseScale;
    quad->vertex[2].depth = RwIm2DGetNearScreenZ();
    quad->vertex[2].color[0] = 255.0f;
    quad->vertex[2].color[1] = 255.0f;
    quad->vertex[2].color[2] = 255.0f;
    quad->vertex[2].color[3] = 255.0f;
    quad->vertex[3].u = x0;
    quad->vertex[3].v = y1;
    quad->vertex[3].invW = inverseScale;
    quad->vertex[3].depth = RwIm2DGetNearScreenZ();
    quad->vertex[3].color[0] = 255.0f;
    quad->vertex[3].color[1] = 255.0f;
    quad->vertex[3].color[2] = 255.0f;
    quad->vertex[3].color[3] = 255.0f;
}

// Provisional name: returns the font's texture[0] raster (fontData->texture[0]); 'texture' vs raster wording
// FUN_00239140
void* bpIFontGetTexture(s32 font)
{
    return ((BpFont*)H_Maestro_GetCampFontSpritePack(font))->texture[0];
}
