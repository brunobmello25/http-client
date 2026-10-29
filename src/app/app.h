#ifndef APP_H
#define APP_H

#include "../base/base_arena.h"
#include "../base/base_core.h"
#include "../base/base_string.h"

#include "clay.h"

typedef enum InputEventKind {
	INPUT_EVENT_CHAR,
	INPUT_EVENT_KEY,
} InputEventKind;

typedef enum InputKey {
	INPUT_KEY_NONE,
	INPUT_KEY_LEFT,
	INPUT_KEY_RIGHT,
	INPUT_KEY_HOME,
	INPUT_KEY_END,
	INPUT_KEY_BACKSPACE,
	INPUT_KEY_DELETE,
} InputKey;

typedef struct InputEvent InputEvent;
struct InputEvent {
	InputEvent *next;
	InputEvent *prev;
	InputEventKind kind;

	InputKey key;
	u8 *bytes;
	u64 len;
};

typedef struct {
	InputEvent *first;
	InputEvent *last;
	u64 count;
} InputQueue;

typedef enum UI_Tab {
	UI_TAB_NONE = -1,
	UI_TAB_REQUESTS,
	UI_TAB_ENVIRONMENTS,
} UI_Tab;

typedef struct {
	UI_Tab active_tab;
	Arena *permanent_arena;
	Arena *frame_arena;
	InputQueue input_queue;
#if ENABLE_HACKY
	// this is hacky, because eventually each request tab will have it's own
	// input buffer, probably with it's own arena. For now, we just have a
	// single input buffer
	i32 input_caret;
	String input_buffer;
#endif
} AppState;

Clay_RenderCommandArray app_update_and_render(AppState *app_state, f32 dt,
											  i32 width, i32 height);

#endif
