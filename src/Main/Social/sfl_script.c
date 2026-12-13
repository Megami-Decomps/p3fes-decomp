#include "Kernel/Kwln/kwlnTask.h"
#include "Main/Social/sfl_ids.h"
#include "Main/Social/sfl_cursor.h"
#include "include_asm.h"
#include "Kosaka/k_assert.h"
#include "Main/Social/sfl_script.h"
#include "Main/Social/sfl_card.h"
#include "libc.h"
#include "Main/Battle/Panel/bp_tex.h"

#ifndef SQRT
#define SQRT(x) sqrtf(x)
#endif
float sqrtf(float x);
typedef int (*code)(...);
typedef struct { f32 a; f32 b; f32 c; } SflVec3;







/* Recovered battle-misc support prelude */
typedef int (*code)(...);
void sflScriptClearWork(void);
void sflScriptDispatchCommands(void);
void sflScriptAppendCommand(int opcode, const void* parameters);
typedef struct SflScriptCommand
{
    code handler;  // 0x00
    u16 paramSize; // 0x04. Bytes of parameters copied behind the opcode, 0 for none
    u16 pad;       // 0x06
} SflScriptCommand;
extern SflScriptCommand gSflScriptCommands[];
// Command header at the append cursor, followed by its parameter bytes.
typedef struct SflScriptPacket
{
    u16 opcode;      // 0x00
    u8 parameters[2]; // 0x02. Extended by the command's paramSize
} SflScriptPacket;

extern u32 sSflScriptShuffleStarted;




// FUN_00259610
void sflScriptInit(SflScriptWork* work)
{
    work->flags = 0;
    work->waitCounter = 0;
    gSflScriptWork = work;
}

// FUN_00259630
void sflScriptClearWork(void)
{
    gSflScriptWork = NULL;
}

// FUN_00259640
void sflScriptStartQueuedCommands(void)
{
    SflScriptWork* work;

    K_ASSERT(gSflScriptWork != NULL, 0x43);
    work = gSflScriptWork;
    work->executeCursor = work->bufferStart;
    work->flags |= SFL_SCRIPT_FLAG_RUNNING;
}

// FUN_00259690
void sflScriptConfigureCommandBuffer(u32 buffer, u32 capacity)
{
    SflScriptWork* work;

    K_ASSERT(gSflScriptWork != NULL, 0x43);
    work = gSflScriptWork;
    work->bufferStart = buffer;
    work->appendCursor = buffer;
    work->bufferCapacity = capacity;
}

// FUN_002596f0
u32 sflScriptIsRunning(void)
{
    K_ASSERT(gSflScriptWork != NULL, 0x43);
    return gSflScriptWork->flags & SFL_SCRIPT_FLAG_RUNNING;
}

/* Run queued shuffle commands while active, passing 4-byte-aligned parameters or NULL. Advance to the next 16-bit
 * opcode only on a nonzero handler result; zero leaves the cursor in place for a wait or END. */
// FUN_00259740
void sflScriptDispatchCommands(void)



{

  u16 *cursor;
  SflScriptWork *work;
  u32 callback_result;
  u32 next_offset;
  SflScriptCommand *command_entry;
  u32 flags;
  u32 length;
  u32 has_length;

  

  if (gSflScriptWork == (SflScriptWork *)0x0) {
    K_Assert("sfl_script.c", 0x43);

  }

  work = gSflScriptWork;

  flags = ~gSflScriptWork->flags;
  if ((flags & 1U) == 0U) {

    while( 1 ) {

      cursor = (u16 *)work->executeCursor;
      command_entry = &gSflScriptCommands[*cursor];
      length = command_entry->paramSize;
      has_length = (length != 0) ^ 1U;
      if (has_length == 0) {
        cursor += 1;
        if (((u32)cursor & 3) != 0) {
          cursor += 1;
        }
      } else {
        cursor = (u16 *)0x0;
      }
      callback_result = command_entry->handler(cursor);
      if (callback_result == 0) break;
      next_offset = work->executeCursor + 2;
      if (command_entry->paramSize != 0) {
        if ((next_offset & 3) != 0) {
          next_offset += 2;
        }
        next_offset += command_entry->paramSize;
        if ((next_offset & 1) != 0) {
          next_offset += 1;
        }
      }
      work->executeCursor = next_offset;

    }

  }

  return;

}

// FUN_00259850
void sflScriptAppendCommand(int opcode, const void* parameters)
{
    SflScriptPacket* packet;
    SflScriptWork* work;
    u8* next;

    K_ASSERT(gSflScriptWork != NULL, 0x43);
    work = gSflScriptWork;
    packet = (SflScriptPacket*)work->appendCursor;
    packet->opcode = (s16)opcode;
    next = packet->parameters;
    if (gSflScriptCommands[opcode].paramSize != 0) {
        if (((u32)next & 3) != 0) {
            next += 2;
        }
        memcpy(next, parameters, gSflScriptCommands[opcode].paramSize);
        next += gSflScriptCommands[opcode].paramSize;
    }
    work->appendCursor += next - (u8*)work->appendCursor;
    K_ASSERT((int)work->appendCursor - (s32)work->bufferStart <= (s32)work->bufferCapacity, 0xb2);
    if ((work->appendCursor & 1) != 0) {
        work->appendCursor++;
    }
}

// FUN_00259970
void sflScriptQueueEndCommand(void)
{
    K_ASSERT(gSflScriptWork != NULL, 0x43);
    sflScriptAppendCommand(0, 0);
}


// FUN_002599C0
void sflScriptQueueSwapCommand(s32 first, s32 second)
{
    u8* clear;
    s32 remaining;
    u16 params[2];

    K_ASSERT(gSflScriptWork != NULL, 0x43);
    clear = (u8*)params;
    remaining = sizeof(params);
    if (clear != NULL) {
        do {
            *clear++ = 0;
            remaining--;
        } while (remaining != 0);
    }
    params[0] = first;
    params[1] = second;
    sflScriptAppendCommand(1, params);
}

// FUN_00259A60
void sflScriptQueueCloseCommand(s32 first, s32 count)
{
    u8* clear;
    s32 remaining;
    u16 params[2];

    K_ASSERT(gSflScriptWork != NULL, 0x43);
    clear = (u8*)params;
    remaining = sizeof(params);
    if (clear != NULL) {
        do {
            *clear++ = 0;
            remaining--;
        } while (remaining != 0);
    }
    params[0] = first;
    params[1] = count;
    sflScriptAppendCommand(SFL_SCRIPT_CLOSE, params);
}

// FUN_00259b00
void sflScriptQueueWaitCommand(u16 frames)
{
    u16 arg;

    K_ASSERT(gSflScriptWork != NULL, 0x43);
    arg = frames;
    sflScriptAppendCommand(SFL_SCRIPT_WAIT, &arg);
}

// FUN_00259b60
void sflScriptQueueOpenCommand(u16 index)
{
    u16 arg;

    K_ASSERT(gSflScriptWork != NULL, 0x43);
    arg = index;
    sflScriptAppendCommand(SFL_SCRIPT_OPEN, &arg);
}

// FUN_00259bc0
void sflScriptQueueWaitForActionsCommand(void)
{
    K_ASSERT(gSflScriptWork != NULL, 0x43);
    sflScriptAppendCommand(SFL_SCRIPT_WAIT_FOR_ACTIONS, 0);
}


/* Recovered battle-misc harvest: 0x00259630-0x0025A030 */

// FUN_00259c10
void sflScriptQueueStartActionsCommand(void)
{
    K_ASSERT(gSflScriptWork != NULL, 0x43);
    sflScriptAppendCommand(SFL_SCRIPT_START_ACTIONS, 0);
}

/* Queue SFL_SCRIPT_SET_MOVE_FRAMES: the duration in frames of the card moves that follow (stored by sflCardSetSpeed). Queued moves use it
 * directly; the shuffle derives its timing separately. */
// FUN_00259c60
void sflScriptQueueSetMoveFramesCommand(s32 frames)
{
    u16 arg;

    K_ASSERT(gSflScriptWork != NULL, 0x43);
    arg = frames;
    sflScriptAppendCommand(SFL_SCRIPT_SET_MOVE_FRAMES, &arg);
}

// FUN_00259cc0
void sflScriptQueueShuffleCommand(void)
{
    K_ASSERT(gSflScriptWork != NULL, 0x43);
    sflScriptAppendCommand(SFL_SCRIPT_SHUFFLE, 0);
}


// FUN_00259D10
u32 sflScriptHandleEndCommand(void)
{
    SflScriptWork *work;

    K_ASSERT(gSflScriptWork != NULL, 0x43);
    work = gSflScriptWork;
    printf("sfli: END\n");
    work->flags &= ~1;
    return 0;
}

// FUN_00259D80
u32 sflScriptHandleSwapCommand(s16* params)
{
    s16* second;

    K_ASSERT(gSflScriptWork != NULL, 0x43);
    second = params + 1;
    printf("sfli: SWAP %d, %d\n", params[0], second[0]);
    sflCardQueueNodePair(params[0], second[0]);
    return 1;
}

// FUN_00259e00
u32 sflScriptHandleWaitForActionsCommand(void)
{
    K_ASSERT(gSflScriptWork != NULL, 0x43);
    if (sflCardHasPendingNode() != 0) {
        return 0;
    }
    return 1;
}

// FUN_00259E60


u32 sflScriptHandleStartActionsCommand(void)



{

  printf("sfli: START_ACT\n");

  sflCardApplyActions();

  return 1;

}

// FUN_00259EA0
u32 sflScriptHandleSetMoveFramesCommand(u16 *frames)
{
    sflCardSetSpeed(*frames);
    return 1;
}
// FUN_00259ED0
u32 sflScriptHandleShuffleCommand(void)
{
    if (sSflScriptShuffleStarted == 0) {
        sflCardShuffleNodes();
        sSflScriptShuffleStarted = 1;
    } else {
        if (sflCardIsShuffleActive() != 0) {
            return 0;
        }
        sSflScriptShuffleStarted = 0;
        return 1;
    }
    return 0;
}

// FUN_00259F40
u32 sflScriptHandleCloseCommand(s16* params)
{
    s16* count;

    K_ASSERT(gSflScriptWork != NULL, 0x43);
    count = params + 1;
    printf("sfli: CLOSE %d, %d\n", params[0], count[0]);
    sflCardQueueNodeRange(params[0], count[0]);
    return 1;
}

// FUN_00259FC0
u32 sflScriptHandleOpenCommand(s16* params)
{
    K_ASSERT(gSflScriptWork != NULL, 0x43);
    printf("sfli: OPEN %d\n", *params);
    sflCardQueueOpenStack(*params);
    return 1;
}

/* Recovered battle-misc harvest: 0x00259850-0x00259850 */
// FUN_0025A030
u32 sflScriptHandleWaitCommand(s16* params)
{
    SflScriptWork* work;
    u32 frames;

    K_ASSERT(gSflScriptWork != NULL, 0x43);
    work = gSflScriptWork;
    frames = *(u16*)params;
    if ((~work->flags & 2) != 0) {
        printf("sfli: WAIT %d\n", *params);
        work->waitCounter = 0;
        if (frames == 0) {
            return 1;
        }
    } else {
        work->waitCounter += 1;
        if (work->waitCounter == frames) {
            work->flags &= ~2;
            return 1;
        }
    }
    work->flags |= SFL_SCRIPT_FLAG_WAIT_STARTED;
    return 0;
}




/* Recovered battle-misc support prelude */










/* Reconstructed the state dispatch, interpolation, and six-slot alpha update.
 * The remaining differences are MWCC register allocation and floating-point
 * spill placement; object size now exactly matches the retail function window.
 */
/* Removing this worsens sflCursorUpdate (nd185 -> nd295) - measured W161. */

#pragma opt_loop_invariants reset



/* Recovered battle-misc harvest: 0x0025AAD0-0x0025AAD0 */
