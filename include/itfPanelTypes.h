#ifndef ITF_PANEL_TYPES_H
#define ITF_PANEL_TYPES_H

#include "Utils.h"
#include "rw/rwplcore.h"

/* Record types the itfMesManager.c and itfPanel.c units (one merged unit until boundary-1) both use. */

typedef struct ItfMesFrame
{
    u8 unk_00[0x04];
    s32 y;      // 0x04
    u8 unk_08[0x04];
    u32 rgba;   // 0x0c
} ItfMesFrame;

#endif
