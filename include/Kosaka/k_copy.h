#ifndef K_COPY_H
#define K_COPY_H

#include "libc.h"

/* memcpy with a SIGNED size, shared by the units whose retail callers evaluate the size argument first: in func_001d4290 (k_unit.c),
 * func_001d7260 (k_fldCamera.c) and func_0024bb30 (brp_res.c) retail loads `lw $a2,...` (the size) before it moves dst and src into
 * $a0/$a1, as if a signed size parameter converted it first; libc.h's size_t memcpy has no conversion node, so the load schedules
 * after the moves (nd 4, 10 and 50). The real memcpy takes size_t; this helper is the one place that says "these callers pass a
 * signed size", instead of a local prototype or an (s32) cast at each call. Used at EVERY memcpy call of those three units, which
 * all stay MATCH; k_vpad.c cannot use it (func_001e7290 gets a bigger frame with it, nd 256) and is NONMATCHING instead. */
static inline void* K_Copy(void* dst, const void* src, s32 size)
{
    return memcpy(dst, src, size);
}

#endif
