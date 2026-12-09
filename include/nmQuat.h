#ifndef NM_QUAT_H
#define NM_QUAT_H

#include "type.h"

struct RtQuat;

void nmQuatSlerp(struct RtQuat* out, const struct RtQuat* first, const struct RtQuat* second, f32 weight);

#endif
