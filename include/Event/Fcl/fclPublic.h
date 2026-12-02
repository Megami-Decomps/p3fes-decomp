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

typedef struct BmdHeader BmdHeader;
u32 func_003c94e0(BmdHeader* bmd);

u8 func_003c9790(u32 resource);

void FUN_003c88d0(void);

void fclMiscSetStatusCode(u32 code);

s32 fclCombine003cf630(void);

s32 fclCombine003cf240(s32 id, s32 mask);

s32 fclCombine003cf3a0(s32 wantAlt);

void fclCombine003cf5d0(void);

u32 func_003c94e0(BmdHeader* bmd);

typedef struct KwlnTask KwlnTask;
void FUN_003cde70(KwlnTask* task, s32 flags);

typedef struct KwlnTask KwlnTask;
typedef struct RwRGBAReal RwRGBAReal;
void FUN_003ce060(KwlnTask* task, RwRGBAReal* value, s32 mode);

typedef struct KwlnTask KwlnTask;
typedef struct RwRGBAReal RwRGBAReal;
void FUN_003ce180(KwlnTask* task, RwRGBAReal* value, s32 mode);

s16 fclCombine003cf160(s32 id, s32 mask);

void fclCombine003cf520(void);

#endif
