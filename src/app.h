#ifndef APP_H
#define APP_H

#include "renderer/renderer.h"

#define APP_UPDATE_AND_RENDER_FN(name)                                         \
	i32 name(R_Rect2DInst *rects, i32 max_rects, i32 width, i32 height)
typedef APP_UPDATE_AND_RENDER_FN(AppUpdateAndRenderFn);

#endif
