#ifndef FMGSLCONT_H
#define FMGSLCONT_H

#include "Utils.h"
u8 FUN_003b44a0(void);
u32 fmGslContFreeNode(int payloadAddress);

typedef struct FmGslContBlock FmGslContBlock;
void fmGslContSetupSubBlocks(FmGslContBlock* block, u8** subBlocks);

#endif