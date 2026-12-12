#ifndef SCECALLS_H
#define SCECALLS_H

#include "type.h"

/* EE kernel and SDK entry points the game calls that have no retail name yet. */

/* Enables interrupts (ei) and returns whether they were enabled before (mfc0 Status, bit 16). */
s32 func_0050d3f0(void);

/* The sound SDK remote call: the command in $a0, everything else spilled to the stack by retail's prologue (a variadic function). */
void func_0051db00(s32 command, ...);

/* A block call taking (destination, source) and returning a status. */
s32 func_00566b08(void* volumeName, const void* directoryData);

#endif
