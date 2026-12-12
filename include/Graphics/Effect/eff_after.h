#ifndef EFF_AFTER_H
#define EFF_AFTER_H

#include "rw/rwplcore.h"

/* eff_after.c (0x1e7f90-0x1ecec0, cut out of k_vpad.c): the one function k_vpad.c still calls. */
void effAfterQueuePush(void* data, const RwV3d* position, const RwV3d* pointB);

#endif
