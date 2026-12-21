#ifndef BASE_CORE_H
#define BASE_CORE_H

#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <stdbool.h>

typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;
typedef int8_t i8;
typedef int16_t i16;
typedef int32_t i32;
typedef int64_t i64;
typedef float f32;
typedef double f64;
typedef i32 b32;
typedef size_t usize;

#define local_persist static

#define KB(X) ((u64)1024 * (u64)X)
#define MB(X) ((u64)1024 * (u64)KB(X))
#define GB(X) ((u64)1024 * (u64)MB(X))
#define TB(X) ((u64)1024 * (u64)GB(X))

#define MemoryZero(ptr, size) memset(ptr, 0, size)
#define MemoryCopy(dst, src, size) memcpy(dst, src, size)
#define MemoryMove(dst, src, size) memmove(dst, src, size)

#if BUILD_INTERNAL
#define Assert(expr)                                                           \
	do {                                                                       \
		if (!(expr)) {                                                         \
			*(volatile int *)0 = 0;                                            \
		}                                                                      \
	} while (0)
#else
#define Assert(expr)
#endif

#define UNUSED(x) ((void)(x))

#define ArrayCount(arr) (sizeof(arr) / sizeof(arr[0]))

#define Max(a, b) ((a > b) ? a : b)
#define Min(a, b) ((a < b) ? a : b)
#define Clamp(a, min, max) (Min(Max(a, min), max))

#define AlignPow2(x, b) (((x) + (b) - 1) & ~((b) - 1))
#define AlignOf(T) __alignof(T)

#endif
