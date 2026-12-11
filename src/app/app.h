#ifndef APP_H
#define APP_H

#include "base/base_arena.h"
#include "input/input.h"
#include "render/render.h"
#include "ui/ui.h"

typedef struct {
	b32 is_initialized;
	i32 window_width, window_height;
	AppInput input;

	Arena* permanent_arena;

	Arena* render_arena;
	RenderState* render;

	UI_Context ui_context;
} AppState;

#define APP_LOOP(name) \
	void name(AppState* state)
typedef APP_LOOP(app_loop_fn);
extern APP_LOOP(app_loop);

#endif
