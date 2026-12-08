#ifndef SFL_SCRIPT_H
#define SFL_SCRIPT_H

#include "Utils.h"

/*
 * Layout recovered from every observed SflScript command-buffer access in the
 * source tree. The buffer start and capacity words are unsigned; the overflow
 * assert compares them as signed ints.
 */

typedef struct SflScriptWork
{
    u32 flags;                         // 0x00
    u32 bufferStart;                   // 0x04
    u32 executeCursor;                 // 0x08
    u32 appendCursor;                  // 0x0c
    u32 bufferCapacity;                // 0x10
    u32 waitCounter;                   // 0x14
} SflScriptWork;

typedef char SflScriptWork_size_must_be_0x18[
    sizeof(SflScriptWork) == 0x18 ? 1 : -1];

void sflCursorInit(void* cursor);

void sflScriptInit(SflScriptWork* work);
void sflScriptClearWork(void);
void sflScriptStartQueuedCommands(void);
void sflScriptConfigureCommandBuffer(u32 buffer, u32 capacity);
u32 sflScriptIsRunning(void);
void sflScriptDispatchCommands(void);
void sflScriptAppendCommand(int opcode, const void* parameters);
void sflScriptQueueEndCommand(void);
void sflScriptQueueSwapCommand(s32 first, s32 second);
void sflScriptQueueCloseCommand(s32 first, s32 count);
void sflScriptQueueWaitCommand(u16 frames);
void sflScriptQueueOpenCommand(u16 index);
void sflScriptQueueWaitForActionsCommand(void);
void sflScriptQueueStartActionsCommand(void);
void sflScriptQueueSetCardValueCommand(s32 value);
void sflScriptQueueShuffleCommand(void);
void sflCursorShutdown(void);

/* sfl_script's work: sfl_card.c's init/destroy stores and clears it, sfl_script.c's functions work on it */
extern SflScriptWork* gSflScriptWork;    // 007ce358

#endif
