#ifndef H_SNDCOM_H
#define H_SNDCOM_H

#include "Utils.h"
void func_0010d950(s16 index);
void func_0010d6f0(s16 index, s16 fileIndex);
void func_0010d7b0(s16 index, s16 fileIndex, void* data0, u32 data0Size, void* data1, u32 data1Size, void* data2, u32 data2Size);
u32 func_0010d910(s16 index);
void func_0010da70(s16 bank, s16 cue);

typedef struct HSfdImage HSfdImage;
HSfdImage* func_0010e500(void* stream);

void* tmxImageWriteCallback(void* stream, void* output);

#endif