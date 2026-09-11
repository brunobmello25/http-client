#ifndef BASE_TYPES_H
#define BASE_TYPES_H

#include <stdint.h>
#include <string.h>

#define per_thread __thread
#define local_persist static
#define global static
#define read_only const
#define inline_function inline static
#define internal_function inline static

#define no_name_mangle
#define root_global                                                            \
	no_name_mangle // NOTE: if we have c++ builds, define no_name_mangle as
				   // extern "C" and use it here
#define root_function static no_name_mangle

#define UNUSED (void)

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

typedef struct u128 u128;
struct u128 {
	u64 u64[2];
};

inline_function b32 U128Match(u128 a, u128 b) {
	return a.u64[0] == b.u64[0] && a.u64[1] == b.u64[1];
}
inline_function u128 U128Zero(void) {
	u128 v = {0};
	return v;
}

typedef enum Corner {
	Corner_Invalid = -1,
	Corner_00,
	Corner_01,
	Corner_10,
	Corner_11,
	Corner_COUNT,
} Corner;

typedef enum Side {
	Side_Invalid = -1,
	Side_Min,
	Side_Max,
	Side_COUNT,
} Side;
#define Side_Flip(s) ((Side)(!(s)))

typedef struct MemberOffset MemberOffset;
struct MemberOffset {
	u64 v;
};

read_only global i64 i64Min = -1 - 0x7FFFFFFFFFFFFFFF;
read_only global i64 i64Max = 0x7FFFFFFFFFFFFFFF;

read_only global u32 SignF32 = 0x80000000;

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

#define DeferLoopChecked(begin, end)                                           \
	for (int _i_ = 2 * !(begin); (_i_ == 2 ? ((end), 0) : !_i_);               \
		 _i_ += 1, (end))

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

#define DLLInsert_NPZ(f, l, p, n, next, prev, zchk, zset)                      \
	(zchk(f)   ? (((f) = (l) = (n)), zset((n)->next), zset((n)->prev))         \
	 : zchk(p) ? (zset((n)->prev), (n)->next = (f),                            \
				  (zchk(f) ? (0) : ((f)->prev = (n))), (f) = (n))              \
			   : ((zchk((p)->next) ? (0) : (((p)->next->prev) = (n))),         \
				  (n)->next = (p)->next, (n)->prev = (p), (p)->next = (n),     \
				  ((p) == (l) ? (l) = (n) : (0))))
#define DLLPushBack_NPZ(f, l, n, next, prev, zchk, zset)                       \
	DLLInsert_NPZ(f, l, l, n, next, prev, zchk, zset)
#define DLLRemove_NPZ(f, l, n, next, prev, zchk, zset)                         \
	(((f) == (n)) ? ((f) = (f)->next, (zchk(f) ? (zset(l)) : zset((f)->prev))) \
	 : ((l) == (n))                                                            \
		 ? ((l) = (l)->prev, (zchk(l) ? (zset(f)) : zset((l)->next)))          \
		 : ((zchk((n)->next) ? (0) : ((n)->next->prev = (n)->prev)),           \
			(zchk((n)->prev) ? (0) : ((n)->prev->next = (n)->next))))

#define DLLPushBack(f, l, n)                                                   \
	DLLPushBack_NPZ(f, l, n, next, prev, CheckNull, SetNull)
#define DLLPushFront(f, l, n)                                                  \
	DLLPushBack_NPZ(l, f, n, prev, next, CheckNull, SetNull)
#define DLLInsert(f, l, p, n)                                                  \
	DLLInsert_NPZ(f, l, p, n, next, prev, CheckNull, SetNull)
#define DLLRemove(f, l, n)                                                     \
	DLLRemove_NPZ(f, l, n, next, prev, CheckNull, SetNull)

#define StackPush_N(f, n, next) ((n)->next = (f), (f) = (n))
#define StackPop_NZ(f, next, zchk) (zchk(f) ? 0 : ((f) = (f)->next))

#define StackPush(f, n) StackPush_N(f, n, next)
#define StackPop(f) StackPop_NZ(f, next, CheckNull)

#define IntFromPtr(p) (u64)(((u8 *)p) - 0)

#define Member(type, member_name) ((type *)0)->member_name
#define OffsetOf(type, member_name) IntFromPtr(&Member(type, member_name))
#define MemberOff(S, member)                                                   \
	(MemberOffset) { OffsetOf(S, member) }
#define MemberFromOff(ptr, type, memoff) (*(type *)((u8 *)ptr + memoff.v))
#define BaseFromMember(type, member_name, ptr)                                 \
	(type *)((u8 *)(ptr) - OffsetOf(type, member_name))

#define EachEnumVal(it, type)                                                  \
	(type it = (type)0; it < type##_COUNT; it = (type)(it + 1))

inline_function f32 AbsoluteValueF32(f32 f) {
	union {
		u32 u;
		f32 f;
	} x;
	x.f = f;
	x.u = x.u & ~SignF32;
	return x.f;
}

#endif
