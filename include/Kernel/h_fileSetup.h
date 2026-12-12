#ifndef H_FILESETUP_H
#define H_FILESETUP_H

#include "Utils.h"

typedef struct KwlnTask KwlnTask;

// 12 bytes (0x0c)
typedef struct HFileSetupStepWork
{
    u32 state;           // 0x00
    u32 step;            // 0x04
    KwlnTask* childTask; // 0x08
} HFileSetupStepWork;

typedef char HFileSetupStepWork_size_must_be_0x0c[sizeof(HFileSetupStepWork) == 0x0c ? 1 : -1];

// 12 bytes (0x0c)
typedef struct HFileSetupControllerWork
{
    u32 phase;                // 0x00
    s32 state;                // 0x04: import result
    KwlnTask* transitionTask; // 0x08
} HFileSetupControllerWork;

typedef char HFileSetupControllerWork_size_must_be_0x0c[sizeof(HFileSetupControllerWork) == 0x0c ? 1 : -1];

// 0x1420 bytes (5152 bytes)
typedef struct HFileSetupSaveWork
{
    u32 state;          // 0x0000
    u32 entryCount;     // 0x0004
    u8 unused0008[0x08];  // 0x0008
    u32 busy;           // 0x0010
    u32 found;          // 0x0014
    u32 pending;        // 0x0018
    u8 unused001c[0x1400];// 0x001c
    KwlnTask* handle;   // 0x141c. The memory-card window task (mcCreateWndProcTask)
} HFileSetupSaveWork;

typedef char HFileSetupSaveWork_size_must_be_0x1420[sizeof(HFileSetupSaveWork) == 0x1420 ? 1 : -1];

void* hmallocCreateChoiceDataFileSetupTask(void);
KwlnTask* hmallocCreateHonpenFileSetupTask(void);
KwlnTask* hmallocCreateGojitudanFileSetupTask(void);
KwlnTask* hmallocCreateTstDvdChkDrawTask(KwlnTask* parent);

#define HFILE_DISC_SCAN_ROOT 0x14

/* Root-disc check states of the test DVD task. */
typedef enum HFileSetupDiscStep
{
    HFILE_DISC_IDLE = 2,
    HFILE_DISC_CHECK_SLPM_664_45 = 3,
    HFILE_DISC_RESET_FOR_SECOND_DISC = 4,
    HFILE_DISC_CHECK_SLPM_666_89 = 5
} HFileSetupDiscStep;

#endif
