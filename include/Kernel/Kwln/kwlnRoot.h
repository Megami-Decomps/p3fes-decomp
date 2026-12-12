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

typedef enum KwlnRootState
{
    KWLN_ROOT_TRY_CREATE_GAME_ROOT = 2,
    KWLN_ROOT_WATCH_HMALLOC_TASK = 3,
    KWLN_ROOT_STOP = 4,
    KWLN_ROOT_START_CHOICE_DATA = 5,
    KWLN_ROOT_WAIT_CHOICE_DATA = 6
} KwlnRootState;

#endif