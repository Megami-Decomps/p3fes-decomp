#ifndef MAIN_OPED_BRP_SEQ_H
#define MAIN_OPED_BRP_SEQ_H

#include "Utils.h"

typedef struct BrpSeqWork BrpSeqWork;

void brpSeqInit(BrpSeqWork *work);
void brpSeqDrawBirthScene(void);
void brpSeqShutdown(void);
u32 brpSeqIsRunning(void);
void brpSeqUpdate(void);
s32 brpSeqCountUpcomingSkills(void);

#endif