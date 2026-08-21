#ifndef BASE_MATH_H
#define BASE_MATH_H

#include "base_core.h"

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

Vec2F32 V2F32(f32 x, f32 y);
Vec2F32 Vec2F32Add(Vec2F32 a, Vec2F32 b);
Vec2F32 Vec2F32AddF32(Vec2F32 a, f32 x);
Vec2F32 Vec2F32Sub(Vec2F32 a, Vec2F32 b);
Vec2F32 Vec2F32SubF32(Vec2F32 a, f32 x);
Vec2F32 Vec2F32Abs(Vec2F32 a);
f32 Vec2F32Length(Vec2F32 a);
#define V2I64(x, y) ((Vec2I64){{x, y}})

Vec2I64 Add2I64(Vec2I64 a, Vec2I64 b);
Vec2I64 Sub2I64(Vec2I64 a, Vec2I64 b);

Vec4F32 V4F32(f32 x, f32 y, f32 z, f32 w);
Vec4F32 Vec4F32Add(Vec4F32 a, Vec4F32 b);
Vec4F32 Vec4F32Scale(Vec4F32 v, f32 s);

Rng2F32 R2F32P(f32 x0, f32 y0, f32 x1, f32 y1);
Rng2F32 Rng2F32Intersect(Rng2F32 a, Rng2F32 b);
#define R1U64(min, max) ((Rng1U64){(min), (max)})

#endif
