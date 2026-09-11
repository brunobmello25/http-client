#ifndef BASE_MATH_H
#define BASE_MATH_H

#include "base_core.h"

typedef enum Axis2 { Axis2_Invalid = -1, Axis2_X, Axis2_Y, Axis2_COUNT } Axis2;

#define Axis2_Flip(a) ((Axis2)(!(a)))

typedef union Vec2F32 Vec2F32;
union Vec2F32 {
	struct {
		f32 x;
		f32 y;
	};
	f32 elements[2];
	f32 e[2];
	f32 v[2];
};

typedef union Vec3F32 Vec3F32;
union Vec3F32 {
	struct {
		f32 x;
		f32 y;
		f32 z;
	};
	f32 elements[3];
	f32 e[3];
	f32 v[3];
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

typedef union Vec2I64 Vec2I64;
union Vec2I64 {
	struct {
		i64 x, y;
	};
	i64 elements[2];
	i64 e[2];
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

typedef struct Rng1F32 Rng1F32;
struct Rng1F32 {
	f32 min;
	f32 max;
};

typedef struct Rng1U64 Rng1U64;
struct Rng1U64 {
	u64 min;
	u64 max;
};

typedef union Rng2I64 Rng2I64;
union Rng2I64 {
	struct {
		Vec2I64 min;
		Vec2I64 max;
	};
	struct {
		Vec2I64 p0;
		Vec2I64 p1;
	};
	struct {
		i64 x0;
		i64 y0;
		i64 x1;
		i64 y1;
	};
	Vec2I64 v[2];
};

////////////////////////////////////////////////////////////////
//- constructors
#define V2(x, y) V2F32((x), (y))
#define V3(x, y, z) V3F32((x), (y), (z))
#define V4(x, y, z, w) V4F32((x), (y), (z), (w))

////////////////////////////////////////////////////////////////
//-

root_function Vec2F32 V2F32(f32 x, f32 y);
root_function Vec2F32 Vec2F32Add(Vec2F32 a, Vec2F32 b);
root_function Vec2F32 Vec2F32AddF32(Vec2F32 a, f32 x);
root_function Vec2F32 Vec2F32Sub(Vec2F32 a, Vec2F32 b);
root_function Vec2F32 Vec2F32SubF32(Vec2F32 a, f32 x);
root_function Vec2F32 Vec2F32Abs(Vec2F32 a);
root_function f32 Vec2F32Length(Vec2F32 a);
#define V2I64(x, y) ((Vec2I64){{x, y}})

root_function Vec3F32 V3F32(f32 x, f32 y, f32 z);

root_function Vec4F32 V4F32(f32 x, f32 y, f32 z, f32 w);
root_function Vec4F32 Vec4F32Add(Vec4F32 a, Vec4F32 b);
root_function Vec4F32 Vec4F32Scale(Vec4F32 v, f32 s);

root_function Rng2F32 R2F32P(f32 x0, f32 y0, f32 x1, f32 y1);

root_function Rng2F32 R2F32(Vec2F32 min, Vec2F32 max);

root_function Rng2F32 Rng2F32Intersect(Rng2F32 a, Rng2F32 b);
#define R1U64(min, max) ((Rng1U64){(min), (max)})

root_function Vec2F32 Dim2F32(Rng2F32 r);
root_function Rng2F32 Pad2F32(Rng2F32 r, f32 x);
root_function Rng2F32 Shift2F32(Rng2F32 r, Vec2F32 v);
root_function b32 Contains2F32(Rng2F32 r, Vec2F32 v);
root_function f32 Clamp1F32(Rng1F32 r, f32 v);

////////////////////////////////////////////////////////////////
//~ Constants

#define PiF32 (3.1415926535897f)
#define InfinityF32 ((F32)INFINITY)

////////////////////////////////////////////////////////////////
//- floating point operations

#define FloorF32(f) floorf(f)
#define CeilF32(f) ceilf(f)
#define RoundF32(f) roundf(f)
#define PowF32(b, exp) powf(b, exp)
#define RadFromTurnsF32(v) ((v) * (2 * PiF32))
#define CosF32(v) cosf(RadFromTurnsF32(v))

#endif
