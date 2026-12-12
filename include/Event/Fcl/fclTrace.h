#ifndef EVENT_FCL_FCLTRACE_H
#define EVENT_FCL_FCLTRACE_H

#include "type.h"

/* The "[%s:%d]" format of the assert-style trace (printf(format, file, line)) that fclMisc.c prints 36 times and fclDestroyMessage
 * (nmCmdList.c) once: a .sdata string of retail's fclMisc.c unit (0x7cd6f8, read through $gp). One declaration for both units. */
extern u32 gTraceLineFormat;
/* The file literal "fclMisc.c" of the same trace (the K_Assert-style second argument, 0x6a3e18: the first string of the fclMisc.c literal pool; the
 * other strings of the pool are the literals of the unit's sprintf formats). */
extern char gFclMiscSourceFile[];

#endif
