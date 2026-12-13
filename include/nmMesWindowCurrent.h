#ifndef NMMESWINDOWCURRENT_H
#define NMMESWINDOWCURRENT_H

#include "type.h"

struct BmdHeader;

u8 nmMesWindowOpenCurrent(struct BmdHeader* message);
u32 nmMesWindowCloseCurrentAndReleaseRowText(void);
/* Retail Fcl consumes the full signed result; 003C78B4 loads it with lb. */
s32 nmMesWindowCurrentOpenState(void);

#endif
