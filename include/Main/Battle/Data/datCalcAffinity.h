#ifndef DATCALCAFFINITY_H
#define DATCALCAFFINITY_H

#include "type.h"

struct DatUnit;

u32 datCalcGetUnitAffinity(struct DatUnit* unit, s16 element);
s16 FUN_00308120(s16 kind, s32 elementMask);
u32 FUN_0030b4b0(struct DatUnit* unit, s16 element);

#endif
