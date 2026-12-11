#ifndef MDL_EFFECT_LIST_H
#define MDL_EFFECT_LIST_H

#include "type.h"

/* List node allocation is 0x14; data blocks allocate 0x10 + payload size.
 * Both counts and pointer words retain their original integer interpretation. */
typedef struct MdlEffectListData {
    const void* payload;
    void* handle;           /* the effect object built from the payload (mdlEffectCreateFromResource / mdlEffectClone) */
    s32 references;
    u32 flags;
} MdlEffectListData;

typedef struct MdlEffectListNode MdlEffectListNode;
struct MdlEffectListNode {
    MdlEffectListData* data;
    u16 matrixIndex;
    u8 pad6[2];
    void* handle;           /* this node's own effect object */
    MdlEffectListNode* previous;
    MdlEffectListNode* next;
};

#endif
