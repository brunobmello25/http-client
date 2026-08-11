#include "renderer.h"

typedef struct R_SoftwareWindow R_SoftwareWindow;
struct R_SoftwareWindow {
	OS_Handle window;
	u32 *pixels;
	i32 width, height;
	R_Rect2DInst *rects;
	i32 rect_count;
};

R_Handle R_WindowEquip(OS_Handle window, i32 width, i32 height) {}

void R_WindowUnequip(OS_Handle window, R_Handle equip) {}

void R_BeginFrame(void) {}

void R_EndFrame(void) {}

void R_WindowStart(R_Handle equip, i32 width, i32 height) {}

void R_WindowSubmit(R_Handle equip, R_Rect2DInst *rects, i32 rect_count) {}

void R_WindowFinish(R_Handle equip) {}

internal_fn R_SoftwareWindow *R_SoftwareWindowFromhandle(R_Handle handle) {
	return (R_SoftwareWindow *)handle.u64[0];
}
