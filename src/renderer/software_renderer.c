#include "software_renderer.h"

#include "../os/os_core.h"

R_Handle R_WindowEquip(OS_Handle window, i32 width, i32 height) {}
void R_WindowUnequip(OS_Handle window, R_Handle equip) {}
void R_BeginFrame(void) {}
void R_EndFrame(void) {}
void R_WindowStart(R_Handle equip, i32 width, i32 height) {}
void R_WindowSubmit(R_Handle equip, R_Rect2DInst *rects, u32 rect_count) {}
void R_WindowFinish(R_Handle equip) {}
