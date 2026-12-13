#ifndef NM_QUAT_H
#define NM_QUAT_H

#include "type.h"

struct RtQuat;

/* Retail variant of slerp: the dot product is built from a z * z' term that is added twice, not the conventional quaternion dot, so this matches retail and is not a standard slerp. */
void nmQuatSlerpRetailVariant(struct RtQuat* out, const struct RtQuat* first, const struct RtQuat* second, f32 weight);

#endif
