#ifndef KWLNROOT_H
#define KWLNROOT_H

#include "Utils.h"

typedef struct KwlnTask KwlnTask;
typedef struct RwCamera RwCamera;
typedef struct RwRGBA RwRGBA;

// 8 bytes
typedef struct KwlnRootWork
{
    u32 state;
    KwlnTask* hmallocTask; // 0x04. Task of hmallocCreateChoiceDataFileSetupTask (state 5), waited on with kwlnTaskExists in states 3 and 6
} KwlnRootWork;

KwlnTask* kwlnRootCreateTask();

#endif