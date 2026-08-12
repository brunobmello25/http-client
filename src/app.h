#ifndef APP_H
#define APP_H

#include "draw/draw_core.h"

#define APP_UPDATE_AND_RENDER_FN(name)                                         \
	void name(D_Bucket *bucket, i32 width, i32 height)
typedef APP_UPDATE_AND_RENDER_FN(AppUpdateAndRenderFn);

#endif
