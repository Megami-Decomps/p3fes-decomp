#ifndef BTL_AI_PICK_TABLE_H
#define BTL_AI_PICK_TABLE_H

#include "Utils.h"

typedef struct BtlAction BtlAction;
typedef s32 (*BtlActionCmd)(BtlAction* action, u32 arg);

typedef struct BtlAiPickEntry
{
    BtlActionCmd callback;
    const char* scriptName;
} BtlAiPickEntry;

extern BtlAiPickEntry gBtlAiPickTable[];

#endif
