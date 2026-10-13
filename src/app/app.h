#ifndef APP_H
#define APP_H

#include "../base/base_arena.h"
#include "../base/base_core.h"
#include "../base/base_string.h"

#include "clay.h"

typedef enum UI_Tab {
	UI_TAB_NONE = -1,
	UI_TAB_REQUESTS,
	UI_TAB_ENVIRONMENTS,
	UI_TAB_COUNT,
} UI_Tab;

typedef enum {
	APP_KEY_NONE,
	APP_KEY_LEFT,
	APP_KEY_RIGHT,
	APP_KEY_HOME,
	APP_KEY_END,
	APP_KEY_BACKSPACE,
	APP_KEY_DELETE,
} App_Key;

typedef struct {
	String text;
	App_Key keys[16];
	i32 key_count;
	u32 mods;
} App_Input;

typedef struct {
	UI_Tab active_tab;
	Arena *permanent_arena;
	Arena *frame_arena;

	App_Input input;
} AppState;

Clay_RenderCommandArray app_update_and_render(AppState *app_state, f32 dt,
											  i32 width, i32 height);

#endif
