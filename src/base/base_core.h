#ifndef BASE_TYPES_H
#define BASE_TYPES_H

#include <stdint.h>
#include <string.h>

typedef int8_t i8;
typedef int16_t i16;
typedef int32_t i32;
typedef int64_t i64;

typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;

typedef u32 b32;

typedef float f32;
typedef double f64;

typedef enum Corner {
	Corner_Invalid = -1,
	Corner_00,
	Corner_01,
	Corner_10,
	Corner_11,
	Corner_COUNT,
} Corner;

#define per_thread __thread
#define local_persist static
#define global static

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

#define ArrayCount(arr) (sizeof(arr) / sizeof(arr[0]))

#define AlignPow2(x, b) (((x) + (b) - 1) & ~((b) - 1))
#define AlignOf(T) __alignof(T)

#define Min(a, b) (a <= b ? a : b)
#define Max(a, b) (a >= b ? a : b)
#define Clamp(x, min, max) (Min(Max((x), (min)), (max)))

#define KB(X) ((u64)1024 * (u64)X)
#define MB(X) ((u64)1024 * (u64)KB(X))
#define GB(X) ((u64)1024 * (u64)MB(X))
#define TB(X) ((u64)1024 * (u64)GB(X))

// TODO: should probably ditch this dependency on libc
// and move it to os layer?
#define MemorySet(dst, value, size) memset((dst), (value), (size))
#define MemoryZero(dst, size) memset((dst), 0, (size))
#define MemoryCopy(dst, src, size) memcpy((dst), (src), (size))

#define MemoryZeroStruct(ptr) MemoryZero((ptr), sizeof(*(ptr)))
#define MemoryZeroArray(arr) MemoryZero((arr), sizeof(arr))
#define MemoryCopyStruct(dst, src)                                             \
	do {                                                                       \
		MemoryCopy((dst), (src), sizeof(*(dst)));                              \
	} while (0)

#define DeferLoop(start, end)                                                  \
	for (b32 _defer_loop_flag = ((start), 1); _defer_loop_flag;                \
		 _defer_loop_flag = ((end), 0))

#define QueuePush_NZ(f, l, n, next, zchk, zset)                                \
	(zchk(f) ? (((f) = (l) = (n)), zset((n)->next))                            \
			 : ((l)->next = (n), (l) = (n), zset((n)->next)))

#define QueuePushFront_NZ(f, l, n, next, zchk, zset)                           \
	(zchk(f) ? (((f) = (l) = (n)), zset((n)->next)) : ((n)->next = (f)),       \
	 ((f) = (n)))

#define CheckNull(p) ((p) == 0)
#define SetNull(p) ((p) = 0)
#define QueuePush(f, l, n) QueuePush_NZ(f, l, n, next, CheckNull, SetNull)
#define QueuePushFront(f, l, n)                                                \
	QueuePushFront_NZ(f, l, n, next, CheckNull, SetNull)

#endif
