#ifndef RENDERER_H
#define RENDERER_H

#include "../base/base_arena.h"
#include "../base/base_core.h"
#include "../os/os_core.h"

typedef union R_Handle R_Handle;
union R_Handle {
	u64 u64[4];
};

typedef struct R_Rect2DInst R_Rect2DInst;
struct R_Rect2DInst {
	Rng2F32 dst_rect;
	Vec4F32 colors[Corner_COUNT];
	f32 corner_radii[Corner_COUNT];
	f32 softness;
	f32 border_thickness;
};

R_Handle R_WindowEquip(OS_Handle window, i32 width, i32 height);
void R_WindowUnequip(OS_Handle window, R_Handle equip);
void R_BeginFrame(void);
void R_EndFrame(void);
void R_WindowStart(R_Handle equip, i32 width, i32 height);
void R_WindowSubmit(R_Handle equip, R_Rect2DInst *rects, i32 rect_count);
void R_WindowFinish(R_Handle equip);

#endif
