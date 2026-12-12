#ifndef MAIN_SOCIAL_SFL_CURSOR_H
#define MAIN_SOCIAL_SFL_CURSOR_H

#include "Utils.h"
#include "rw/rwcore.h"
#include "Main/Social/sfl_count.h"

typedef struct SflCursorEntry {
  s32 alpha;
  s32 cardTintStrength;
  u8 padding[8];
  RwIm2DVertex highlight[4];
  RwIm2DVertex overlay[4];
} SflCursorEntry;

typedef char SflCursorEntrySizeCheck[(sizeof(SflCursorEntry) == 0x210) ? 1 : -1];

typedef struct SflCursorWork {
  u32 flags;
  RwV3d origin;
  RwV3d destination;
  RwV3d location;
  s32 frame;
  u32 previous;
  s32 active;
  s32 timer;
  u8 padding[8];
  SflCursorEntry entries[6];
  u32 state;
  u8 statePadding[0x0c];
  RwIm2DVertex primary[4];
  RwIm2DVertex secondary[4];
  RwIm2DVertex tertiary[4];
} SflCursorWork;

void sflCursorInit(SflCursorWork* work);

void sflCursorDraw(void);
void sflCursorStart(void);
void sflCursorUpdate(void);
void sflCursorHide(void);
void sflCursorMoveTo(u32 cardIndex);
void sflCursorChangeSelection(u32 cursorId);
void sflCountInit(SflCountWork* work);
void datInitShufflePickCounter(void);

/* sfl_cursor's work: sfl_script.c's init/destroy stores and clears it, sfl_cursor.c's functions work on it */
extern SflCursorWork* gSflCursorWork;    // 007ce360

#endif