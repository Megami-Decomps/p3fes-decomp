#ifndef MAIN_OPED_BRPSEQPARAM_H
#define MAIN_OPED_BRPSEQPARAM_H

#include "type.h"

typedef struct BrpSeqParam {
    u32 unitId;             /* 0x00 */
    u16 personaId;          /* 0x04 */
    u16 pad_0x06;           /* 0x06 */
} BrpSeqParam;

void brpSeqStart(const BrpSeqParam *param);
void brpRootStartPersonaGrowth(const BrpSeqParam *param);

#endif
