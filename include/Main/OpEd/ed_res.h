#ifndef MAIN_OPED_ED_RES_H
#define MAIN_OPED_ED_RES_H

#include "Utils.h"
void edResShutdown(void);
void edResUpdate(void);
void edResRequest(void);
u32 edResCheckRequest(void);
void edResDestroy(void);
const u32* edResGetStream(void);

#endif