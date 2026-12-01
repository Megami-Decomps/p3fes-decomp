#ifndef LIBC_H
#define LIBC_H

#include "type.h"

/* The CodeWarrior MSL C library as the game's code calls it: ONE declaration of each function (tools/proto_conflicts.py keeps it so).
 * The definitions are vendor code (src/libc_core.c, src/lib/sce/libm); a unit includes this header instead of writing its own
 * prototype. The types are the C library's: a local `void memcpy(...)`, an `int strlen(...)` or a K&R `u32 strcat();` is a second
 * opinion about the callee that the call sites then compile against. */

/* string.h */
#ifndef LIBC_VIEW_MEMCPY /* a unit whose retail TU saw another memcpy declares its own view (config/retail_view_allowlist.txt) */
void* memcpy(void* dst, const void* src, size_t size);
#endif
void* memmove(void* dst, const void* src, size_t size);
void* memset(void* dst, int value, size_t size);
int memcmp(const void* left, const void* right, size_t size);
size_t strlen(const char* string);
char* strcpy(char* dst, const char* src);
char* strncpy(char* dst, const char* src, size_t size);
char* strcat(char* dst, const char* src);
char* strchr(const char* string, int character);
int strcmp(const char* left, const char* right);
int strncmp(const char* left, const char* right, size_t size);
int strcasecmp(const char* left, const char* right);

/* stdio.h */
int printf(const char* fmt, ...);
int sprintf(char* buffer, const char* fmt, ...);
int sscanf(const char* input, const char* fmt, ...);

/* stdlib.h (atoi and vsprintf are left out until the files that declare them with other types are typed: src/sce/libmc2.c defines
 * `u64 atoi(u64)`, mt_evtMisc.c passes a u8 buffer to vsprintf) */
void qsort(void* base, size_t count, size_t width, int (*compare)(const void*, const void*));
void* realloc(void* block, size_t size);

/* math.h */
f64 fabs(f64 value);
f64 copysign(f64 value, f64 sign);
f32 copysignf(f32 value, f32 sign);
f64 ldexp(f64 value, s32 exponent);
f32 scalbnf(f32 value, s32 exponent);
f32 sqrtf(f32 x);
f32 atan2f(f32 y, f32 x);

#endif
