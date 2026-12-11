#ifndef BP_MISC_H
#define BP_MISC_H

#include "type.h"

struct BtlUnit;

struct BtlUnit* bpMiscFindUnitById(u32 id);
struct BtlUnit* bpMiscFindPartyUnitByCharId(u32 id);
u32 bpMiscGetPartyUnitCharId(u32 index);
int bpMiscCountPartyUnits(void);
u32 bpMiscGetSupportKind(void);

#endif
