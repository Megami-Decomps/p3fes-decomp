#ifndef MAIN_OPED_BRPSEQPARAM_H
#define MAIN_OPED_BRPSEQPARAM_H

#include "type.h"

typedef struct BrpSeqParam {
    u32 suppressBirthReward;             /* 0x00. Bit 0 set blocks the birth reward (br_root.c passes 0, the fclCombine level-up scene 1); not a unit id */
    u16 personaId;          /* 0x04 */
    u16 pad_0x06;           /* 0x06 */
} BrpSeqParam;

void brpSeqStart(const BrpSeqParam *param);
void brpRootStartPersonaGrowth(const BrpSeqParam *param);

#endif
