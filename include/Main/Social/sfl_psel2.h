#ifndef MAIN_SOCIAL_SFL_PSEL2_H
#define MAIN_SOCIAL_SFL_PSEL2_H

#include "Utils.h"
#include "Main/Social/sfl_psel.h"
void sflPselOverlayOpen(void);
void sflPselOverlayClose(void);
void sflPselOverlayStartOpenAnim(void);
void sflPselDrawScreen(void);
u32 sflPselOverlayIsAnimating(void);
void sflPselOverlayStartCloseAnim(void);
void sflPselOverlayUpdateAnim(void); /* per-frame step of an open or close transition (frame 0..10), then clears the animating flag and draws */

/* sfl_psel2's work: br_item.c's init stores it, sfl_psel2.c's functions work on it */
extern SflPselOverlayWork* gSflPsel2Work;                // 007ce378

void sflPselDrawFrame(void);

#endif