#include "base_math.h"
#include "base_core.h"
#include <math.h>

Vec2F32 V2F32(f32 x, f32 y) { return (Vec2F32){{x, y}}; }
Vec2F32 Vec2F32Add(Vec2F32 a, Vec2F32 b) { return V2F32(a.x + b.x, a.y + b.y); }
Vec2F32 Vec2F32AddF32(Vec2F32 a, f32 x) { return V2F32(a.x + x, a.y + x); }
Vec2F32 Vec2F32Sub(Vec2F32 a, Vec2F32 b) { return V2F32(a.x - b.x, a.y - b.y); }
Vec2F32 Vec2F32SubF32(Vec2F32 a, f32 x) { return V2F32(a.x - x, a.y - x); }
Vec2F32 Vec2F32Abs(Vec2F32 a) { return V2F32(fabsf(a.x), fabsf(a.y)); }
f32 Vec2F32Length(Vec2F32 a) { return sqrtf(a.x * a.x + a.y * a.y); }

Vec3F32 V3F32(f32 x, f32 y, f32 z) { return (Vec3F32){{x, y, z}}; }

Vec4F32 V4F32(f32 x, f32 y, f32 z, f32 w) { return (Vec4F32){{x, y, z, w}}; }
Vec4F32 Vec4F32Add(Vec4F32 a, Vec4F32 b) {
	return V4F32(a.x + b.x, a.y + b.y, a.z + b.z, a.w + b.w);
}
Vec4F32 Vec4F32Scale(Vec4F32 v, f32 s) {
	return V4F32(v.x * s, v.y * s, v.z * s, v.w * s);
}

Rng2F32 R2F32P(f32 x0, f32 y0, f32 x1, f32 y1) {
	Rng2F32 result = {0};
	result.x0 = x0;
	result.y0 = y0;
	result.x1 = x1;
	result.y1 = y1;
	return result;
}

Rng2F32 Rng2F32Intersect(Rng2F32 a, Rng2F32 b) {
	return R2F32P(Max(a.x0, b.x0), Max(a.y0, b.y0), Min(a.x1, b.x1),
				  Min(a.y1, b.y1));
}

Vec2F32 Dim2F32(Rng2F32 r) {
	return V2F32(AbsoluteValueF32(r.max.x - r.min.x),
				 AbsoluteValueF32(r.max.y - r.min.y));
}

Rng2F32 R2F32(Vec2F32 min, Vec2F32 max) { return (Rng2F32){{min, max}}; }

Rng2F32 Pad2F32(Rng2F32 r, f32 x) {
	return R2F32P(r.x0 - x, r.y0 - x, r.x1 + x, r.y1 + x);
}

Rng2F32 Shift2F32(Rng2F32 r, Vec2F32 v) {
	r.x0 += v.x;
	r.y0 += v.y;
	r.x1 += v.x;
	r.y1 += v.y;
	return r;
}

b32 Contains2F32(Rng2F32 r, Vec2F32 v) {
	return (r.min.x <= v.x && v.x <= r.max.x) &&
		   (r.min.y <= v.y && v.y <= r.max.y);
}

f32 Clamp1F32(Rng1F32 r, f32 v) {
	v = Clamp(v, r.min, r.max);
	return v;
}
