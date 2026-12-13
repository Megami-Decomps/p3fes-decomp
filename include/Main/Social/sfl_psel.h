#ifndef SFL_PSEL_H
#define SFL_PSEL_H

#include "Utils.h"
#include "rw/rwplcore.h"
#include "fr_font_internal.h"
#include "Main/Battle/Cmd/bp_list.h"

/*
 * Layout recovered from sfl_psel.c and br_root.c (work + 0x23280..0x29320).
 */
typedef struct SflPselSprite
{
    RwIm2DVertex vertices[4]; // 0x000
} SflPselSprite;

typedef char SflPselSprite_size_must_be_0x100[
    sizeof(SflPselSprite) == 0x100 ? 1 : -1];

typedef struct SflPselEntry
{
    u32 flags;          // 0x00
    u16 id;             // 0x04
    u16 pad_0x06;       // 0x06
    u32 arcana;         // 0x08
    u32 level;          // 0x0c
} SflPselEntry;

typedef char SflPselEntry_size_must_be_0x10[
    sizeof(SflPselEntry) == 0x10 ? 1 : -1];

typedef struct SflPselPanel
{
    SflPselSprite bg[3];            // 0x000
    SflPselSprite arcanaBg;         // 0x300
    SflPselSprite arcanaIcon;       // 0x400
    SflPselSprite equipIcon;        // 0x500
    SflPselSprite lvLabel;          // 0x600
    SflPselSprite levelDigits[2];   // 0x700
    FrFontLineLayout* fontHandle;   // 0x900
    u8 pad_0x904[0x0c];             // 0x904
} SflPselPanel;

typedef char SflPselPanel_size_must_be_0x910[
    sizeof(SflPselPanel) == 0x910 ? 1 : -1];

typedef struct SflPselWork
{
    u32 flags;                          // 0x0000
    s32 entryCount;                     // 0x0004
    u32 stockCapacity;                  // 0x0008. Flag-based stock capacity (datPersonaGetHeroStockCapacity), separate from the current count (activeCount) and from entryCount; the capacity digits show it
    s32 visibleCount;                   // 0x000c
    SflPselEntry entries[20];           // 0x0010
    SflPselPanel panels[8];             // 0x0150
    SflPselPanel previewPanel;          // 0x49d0
    u32 orderIndices[20];               // 0x52e0
    s32 activeCount;                    // 0x5330
    u32 state;                          // 0x5334
    u32 subState;                       // 0x5338
    u32 pad_0x533c;                     // 0x533c
    SflPselSprite header[2];            // 0x5340 (left, right)
    SflPselSprite footer[2];            // 0x5540 (left, right)
    SflPselSprite countFrame;           // 0x5740
    SflPselSprite activeCountDigits[2]; // 0x5840
    SflPselSprite stockCapacityDigits[2];  // 0x5a40
    f32 listAlpha;                      // 0x5c40
    s32 fadeFrame;                      // 0x5c44
    u32 fadeDir;                        // 0x5c48
    f32 previewAlpha;                   // 0x5c4c
    s32 previewFadeFrame;               // 0x5c50
    u32 previewFadeDir;                 // 0x5c54
    u32 previewEntryIndex;              // 0x5c58
    BpListWork cursor;                  // 0x5c5c
    SflPselSprite scrollBarTop;         // 0x5c90
    SflPselSprite scrollBarMid;         // 0x5d90
    SflPselSprite scrollBarBottom;      // 0x5e90
    SflPselSprite scrollBarThumb;       // 0x5f90
    u32 confirmChoice;                  // 0x6090
    u8 pad_0x6094[0x0c];                // 0x6094
} SflPselWork;

typedef char SflPselWork_size_must_be_0x60a0[
    sizeof(SflPselWork) == 0x60a0 ? 1 : -1];

// 0x8d0 bytes. Overlay panel work area of the persona-change screen (gSflPsel2Work), initialized by sflPselOverlayInit.
// quad34..quad3a are named after the frame of the persona-change sprite each one shows (sflPselOverlayOpen).
typedef struct SflPselOverlayWork
{
    u32 flags;                  // 0x000
    u32 mode;                   // 0x004
    s32 frame;                  // 0x008. Frame (0..10) of the current open or close transition; both modes count up and reset it (sflPselOverlayUpdateAnim)
    u32 pad_0c;                // 0x00c
    RwIm2DVertex bg0[4];        // 0x010
    RwIm2DVertex bg1[4];        // 0x110
    RwIm2DVertex bg2[4];        // 0x210
    RwIm2DVertex fadeQuad[4];   // 0x310
    RwIm2DVertex quad34[4];     // 0x410
    RwIm2DVertex quad35[4];     // 0x510
    RwIm2DVertex quad36[4];     // 0x610
    RwIm2DVertex quad3a[4];     // 0x710
    RwIm2DVertex tri[3];        // 0x810
} SflPselOverlayWork;

typedef char SflPselOverlayWork_size_must_be_0x8d0[sizeof(SflPselOverlayWork) == 0x8d0 ? 1 : -1];

void sflPselInit(SflPselWork* work);
void sflPselShutdown(void);
void sflPselOpen(void);
void sflPselUpdate(void);
void sflPselClose(void);
u32 sflPselIsRunning(void);
void sflPselDraw(void);
void sflPselCreateRowTexts(void);
void sflPselReleaseRowTexts(void);
void sflPselRebuildRowTexts(void);
void sflPselGetKeptNewPersonas(u16* ids, s32* count);
void sflPselGetDismissedPersonas(u16* ids, s32* count);
void sflPselAddIncomingPersona(u16 personaId);
void sflPselRefreshRows(void);
void sflPselLayoutScreen(void);
void* sflPselGetArcanaFrame(u32 arcana);
void sflPselSetDigitFrames(SflPselSprite* sprites, s32 capacity, u32 value);
void sflPselSetDigitFrame(void* glyph, s32 digit);
void sflPselLayoutActiveCount(SflPselSprite* glyphs, s32 capacity, u32 value, const f32* origin);
void sflPselLayoutTotalCount(SflPselSprite* glyphs, s32 capacity, u32 value, const f32* origin);
void sflPselStartListFadeIn(void);
void sflPselBuildPanel(SflPselPanel* panel, const SflPselEntry* entry, s32 selected);
void sflPselPlacePanel(SflPselPanel* panel, const SflPselEntry* entry, s32 selected, const f32* origin, f32 alpha);
void sflPselDrawPanel(SflPselPanel* panel, const SflPselEntry* entry, s32 selected);
void sflPselOpenPreview(void);
void sflPselStartPreviewFadeOut(void);
void sflPselReleasePreview(void);
void sflPselConfirmEntry(void);

#endif
