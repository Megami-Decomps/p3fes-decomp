#ifndef MAIN_OPED_BP_SELECT_H
#define MAIN_OPED_BP_SELECT_H

#include "Utils.h"
void bpSelectShutdown(void);
void bpSelectUpdate(void);
void bpSelectDraw(void);
void bpSelectShow(void);
void bpSelectHide(void);

typedef enum BpSelectFlags
{
    BP_SELECT_FLAG_SHOWN  = 0x1,
    BP_SELECT_FLAG_HIDING = 0x2
} BpSelectFlags;

#endif