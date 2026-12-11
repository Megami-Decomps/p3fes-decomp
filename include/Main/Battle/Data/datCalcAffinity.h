#ifndef DATCALCAFFINITY_H
#define DATCALCAFFINITY_H

#include "type.h"

struct DatUnit;

u32 datCalcGetUnitAffinity(struct DatUnit* unit, s16 element);
s16 datCalcBadStatusFlagToElement(s16 kind, s32 elementMask);
u32 datCalcGetUnitElementAffinity(struct DatUnit* unit, s16 element);

#endif
