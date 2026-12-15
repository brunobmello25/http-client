#ifndef BASE_MATH_H
#define BASE_MATH_H

#include "base_core.h"

typedef struct {
	f32 x, y;
} Vec2;

typedef struct {
	Vec2 min, max;
} Rect;

typedef struct {
	u32 r, g, b, a;
} Color32;

// TODO: these helpers should be inline but for some reason
// im having linker errors when trying to load the app dll
Vec2 v2sub(Vec2 a, Vec2 b);
Vec2 v2(f32 a, f32 b);
Rect r2(f32 a, f32 b, f32 c, f32 d);
b32 coloreq(Color32 a, Color32 b);

#define COLOR32_ZERO        ((Color32){0, 0, 0,   0})
#define COLOR32_BLACK       ((Color32){0, 0, 0, 255})
#define COLOR32_WHITE       ((Color32){255, 255, 255, 255})
#define COLOR32_CREAM       ((Color32){220, 220, 220, 255})
#define COLOR32_RED         ((Color32){255, 0, 0, 255})
#define COLOR32_GREEN       ((Color32){0, 255, 0, 255})
#define COLOR32_BLUE        ((Color32){0, 0, 255, 255})
#define COLOR32_YELLOW      ((Color32){255, 255, 0, 255})
#define COLOR32_CYAN        ((Color32){0, 255, 255, 255})
#define COLOR32_MAGENTA     ((Color32){255, 0, 255, 255})
#define COLOR32_GRAY        ((Color32){128, 128, 128, 255})
#define COLOR32_TRANSPARENT ((Color32){0, 0, 0, 0})

#endif
