#ifndef MAIN_OPED_ED_SR_H
#define MAIN_OPED_ED_SR_H

#include "Utils.h"
#include "Kernel/Kwln/kwlnTask.h"
void edSrUpdate(void);
void edSrStartCredits(void);
void* edSrUpdateEdsrTask(KwlnTask* task);
void* edSrUpdateEdsrDrawTask(KwlnTask* task);
void edSrDestroyEdsrTask(KwlnTask* task);
u32 edSrRunCredits(void);

#endif