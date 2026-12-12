#ifndef MAIN_BATTLE_RESULT_BRP_RESOURCE_H
#define MAIN_BATTLE_RESULT_BRP_RESOURCE_H

#include "Utils.h"

/* BrpResWork request and loaded bits. */
typedef enum BrpResource
{
    BRP_RES_BIRTH_ARCHIVE = 0x1,
    BRP_RES_COMBINE_MESSAGES = 0x2
} BrpResource;

/* Entry of the persona-grow resource pack: where the entry's data starts (from the pack's start) and its size. */
typedef struct BrpResourceEntry
{
    u32 offset;
    u32 size;
} BrpResourceEntry;

/* Header of the persona-grow resource pack brpRootLoadResourcePack reads (op_fade_mid.h): a count of 3 entries (0: result data, 1 and 2: the two icon textures). */
typedef struct BrpResourceHeader
{
    u8 pad_0000[4];
    u16 count;
    u16 pad6;
    BrpResourceEntry entries[3];
} BrpResourceHeader;

#endif
