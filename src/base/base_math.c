#include "base_math.h"

Vec2 v2sub(Vec2 a, Vec2 b) {
	return (Vec2){
		.x = a.x - b.x,
		.y = a.y - b.y,
	};
}

Vec2 v2(f32 a, f32 b) { return (Vec2){.x=a, .y=b}; }

Rect r2(f32 x, f32 y, f32 w, f32 h) {
	return (Rect){
		.min.x = x,
		.min.y = y,
		.max.x = x + w,
		.max.y = y + h,
	};
}

b32 coloreq(Color32 a, Color32 b) {
	return (a.r == b.r &&
		a.g == b.g &&
		a.b == b.b &&
		a.a == b.a);
}
