#ifndef EVENT_FCL_FCLPUBLIC_H
#define EVENT_FCL_FCLPUBLIC_H

#include "type.h"

struct FclShopReward;

/* Facility slot queries and text helpers also used by the Camp UI. */
void FUN_00403130(s32 x, s32 y, s32 depth, s32 color, s32 unk0, s32 unk1, s32 slot);
void FUN_00403220(s32 x, s32 y, s32 depth, s32 color, s32 unk0, s32 unk1, s32 slot);
s32 FUN_00403380(s16 slot);
s16 FUN_00403740(s16 slot);
s32 FUN_00403800(s16 slot);
s32 FUN_00403830(s16 slot);
struct FclShopReward *FUN_00403880(s16 slot);
s32 FUN_00403900(s16 slot);

#endif
