#include "base_math.h"

Vec2 v2sub(Vec2 a, Vec2 b) {
	return (Vec2){
		.x = a.x - b.x,
		.y = a.y - b.y,
	};
}

Vec2 v2(f32 a, f32 b) { return (Vec2){.x=a, .y=b}; }

Rect r2(f32 a, f32 b, f32 c, f32 d) {
	Rect result = {0};
	result.min.x = a;
	result.min.y = b;
	result.max.x = c;
	result.max.y = d;
	return result;
}
