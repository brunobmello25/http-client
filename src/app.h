#ifndef APP_H
#define APP_H

#include "base/base.h"

typedef struct {
	void *pixels;
	i32 width;
	i32 height;
} AppBackbuffer;

#define APP_UPDATE_AND_RENDER_FN(name) void name(AppBackbuffer *backbuffer)
typedef APP_UPDATE_AND_RENDER_FN(AppUpdateAndRenderFn);

#endif
