#ifndef BASE_TYPES_H
#define BASE_TYPES_H

#include <stdbool.h>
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

typedef float f32;
typedef double f64;

typedef size_t usize;

typedef enum Corner {
	Corner_Invalid = -1,
	Corner_00,
	Corner_01,
	Corner_10,
	Corner_11,
	Corner_COUNT,
} Corner;

typedef union Vec2F32 Vec2F32;
union Vec2F32 {
	struct {
		f32 x;
		f32 y;
	};
	f32 elements[2];
	f32 e[2];
};

typedef union Vec4F32 Vec4F32;
union Vec4F32 {
	struct {
		f32 x;
		f32 y;
		f32 z;
		f32 w;
	};
	struct {
		f32 r;
		f32 g;
		f32 b;
		f32 a;
	};
	f32 elements[4];
	f32 e[4];
};

typedef union Rng2F32 Rng2F32;
union Rng2F32 {
	struct {
		Vec2F32 min;
		Vec2F32 max;
	};
	struct {
		Vec2F32 p0;
		Vec2F32 p1;
	};
	struct {
		f32 x0;
		f32 y0;
		f32 x1;
		f32 y1;
	};
	Vec2F32 v[2];
};

#define internal_fn static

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

#define KB(X) ((u64)1024 * (u64)X)
#define MB(X) ((u64)1024 * (u64)KB(X))
#define GB(X) ((u64)1024 * (u64)MB(X))
#define TB(X) ((u64)1024 * (u64)GB(X))

// TODO: should probably ditch this dependency on libc
#define MemorySet(dst, value, size) memset((dst), (value), (size))
#define MemoryZero(dst, size) memset((dst), 0, (size))
#define MemoryCopy(dst, src, size) memcpy((dst), (src), (size))

#define MemoryZeroStruct(ptr) MemoryZero((ptr), sizeof(*(ptr)))
#define MemoryZeroArray(arr) MemoryZero((arr), sizeof(arr))
#define MemoryCopyStruct(dst, src)                                             \
	do {                                                                       \
		MemoryCopy((dst), (src), sizeof(*(dst)));                              \
	} while (0)

#endif
