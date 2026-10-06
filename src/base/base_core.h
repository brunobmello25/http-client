#ifndef BASE_CORE_H
#define BASE_CORE_H

#include <stdint.h>
#include <string.h>

typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;

typedef int8_t i8;
typedef int16_t i16;
typedef int32_t i32;
typedef int64_t i64;
typedef i32 b32;

typedef float f32;
typedef double f64;

#define local_persist static

#define AlignPow2(x, b) (((x) + (b) - 1) & ~((b) - 1))

#define KB(X) ((u64)1024 * (u64)X)
#define MB(X) ((u64)1024 * (u64)KB(X))
#define GB(X) ((u64)1024 * (u64)MB(X))
#define TB(X) ((u64)1024 * (u64)GB(X))

#define Min(a, b) ((a) < (b) ? (a) : (b))
#define Max(a, b) ((a) > (b) ? (a) : (b))
#define Clamp(x, min, max) (Min(Max((x), (min)), (max)))

#define ArrayCount(arr) (sizeof(arr) / sizeof((arr)[0]))

#if BUILD_INTERNAL
#define Assert(expr)                                                                               \
	do {                                                                                           \
		if (!(expr)) {                                                                             \
			*(volatile int *)0 = 0;                                                                \
		}                                                                                          \
	} while (0)
#else
#define Assert(expr)
#endif

#define AlignOf(T) __alignof(T)

#define MemoryZero(ptr, size) memset((ptr), 0, (size))

#endif
