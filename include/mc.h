#ifndef MC_H
#define MC_H

#include "Kernel/Kwln/kwlnTask.h"

/* The memory-card window tasks of mc.c that other units create and query. */
s32 mcIsSaveCompleted(KwlnTask* task);
KwlnTask* mcCreateWndProcTask(KwlnTask* parent, s32 mode);
void mcShowMessage(KwlnTask* task, s32 messageId);
void mcCloseMessage(KwlnTask* task);
s32 mcPollMessageAnswer(KwlnTask* task);

#endif
