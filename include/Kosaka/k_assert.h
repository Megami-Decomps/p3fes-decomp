#ifndef K_ASSERT_H
#define K_ASSERT_H

#include "Utils.h"

#define K_ASSERT(condition, line) \
    do                                  \
    {                                   \
        if (!(condition))               \
        {                               \
            K_Assert(__FILE__, (line)); \
        }                               \
    } while (0)

#define K_ABORT_STUB(str, line) K_AbortStub((str), __FILE__, (line))

void K_Assert(const char* file, s32 line);
void K_AbortStub(const char* message, const char* file, s32 line);

#endif