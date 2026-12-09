#ifndef K_SEQUENCE_H
#define K_SEQUENCE_H

#include "Utils.h"

// 8 bytes
typedef struct DungeonSeq
{
    u32 floor;  // 0x00
    u32 entryId; // 0x04
} SeqDungeon;

void K_Seq_CallField(s32 isRestored, void* seqData);
s32 K_Seq_ExitField(void);
s32 K_Seq_CheckField(void);

void K_Seq_CallField2(s32 isRestored, void* seqData);
s32 K_Seq_ExitField2(void);
s32 K_Seq_CheckField2(void);

void K_Seq_CallDungeon(s32 isRestored, void* seqData);
s32 K_Seq_ExitDungeon(void);
s32 K_Seq_CheckDungeon(void);

#endif