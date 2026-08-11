#include "base_math.h"
#include <math.h>

Vec2F32 V2F32(f32 x, f32 y) { return (Vec2F32){{x, y}}; }
Vec2F32 Vec2F32Add(Vec2F32 a, Vec2F32 b) { return V2F32(a.x + b.x, a.y + b.y); }
Vec2F32 Vec2F32AddF32(Vec2F32 a, f32 x) { return V2F32(a.x + x, a.y + x); }
Vec2F32 Vec2F32Sub(Vec2F32 a, Vec2F32 b) { return V2F32(a.x - b.x, a.y - b.y); }
Vec2F32 Vec2F32SubF32(Vec2F32 a, f32 x) { return V2F32(a.x - x, a.y - x); }
Vec2F32 Vec2F32Abs(Vec2F32 a) { return V2F32(fabsf(a.x), fabsf(a.y)); }
f32 Vec2F32Length(Vec2F32 a) { return sqrtf(a.x * a.x + a.y * a.y); }
