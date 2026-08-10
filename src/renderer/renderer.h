#ifndef RENDERER_H
#define RENDERER_H

#include "../base/base_core.h"

typedef struct R_Rect2DInst R_Rect2DInst;
struct R_Rect2DInst {
	Rng2F32 dst_rect;
	Vec4F32 colors[Corner_COUNT];
	f32 corner_radii[Corner_COUNT];
	f32 softness;
	f32 border_thickness;
};

void R_BeginFrame(void);
void R_EndFrame(void);
void R_WindowStart(i32 width, i32 height);
void R_WindowSubmit(R_Rect2DInst *rects, u32 rect_count);
void R_WindowFinish(void);

#endif
