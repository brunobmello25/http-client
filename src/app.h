#ifndef APP_H
#define APP_H

#include "renderer/renderer.h"

u32 app_update_and_render(R_Rect2DInst *rects, u32 max_rects, i32 width,
						  i32 height);

#endif
