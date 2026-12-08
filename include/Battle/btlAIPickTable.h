#ifndef BTL_AI_PICK_TABLE_H
#define BTL_AI_PICK_TABLE_H

#include "Utils.h"
#include "GameIds/aiPickIds.h"

typedef struct BtlAction BtlAction;
typedef s32 (*BtlActionCmd)(BtlAction* action, u32 arg);

typedef struct BtlAiPickEntry
{
    BtlActionCmd callback;
    const char* scriptName;
} BtlAiPickEntry;

/* Indexed by BtlAiPickId (GameIds/aiPickIds.h): the pick of an AI script's packed action word (pick << 24 | value). */
extern BtlAiPickEntry gBtlAiPickTable[];

#endif
