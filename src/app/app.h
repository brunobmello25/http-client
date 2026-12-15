#ifndef APP_H
#define APP_H

#include "base/base_arena.h"
#include "input/input.h"
#include "platform/platform_api.h"
#include "render/render.h"
#include "ui/ui.h"

typedef struct {
	b32 is_initialized;
	i32 window_width, window_height;
	AppInput input;

	PlatformAPI platform;

	Arena* permanent_arena;

	Arena* render_arena;
	RenderState* render;

	UI_Context ui_context;

#if ENABLE_HACKY
	char url_buf[1024];
	UI_TextEdit url_edit;
#endif
} AppState;

#define APP_LOOP(name) \
	void name(AppState* state)
typedef APP_LOOP(app_loop_fn);
extern APP_LOOP(app_loop);

#endif
