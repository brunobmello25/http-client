#ifndef APP_H
#define APP_H

#include "../base/base_arena.h"
#include "../base/base_core.h"

#include "clay.h"

typedef enum InputEventKind {
	INPUT_EVENT_CHAR,
	INPUT_EVENT_KEY,
} InputEventKind;

typedef struct InputEvent InputEvent;
struct InputEvent {
	InputEvent *next;
	InputEvent *prev;
	InputEventKind kind;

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
	UI_TAB_COUNT,
} UI_Tab;

typedef struct {
	UI_Tab active_tab;
	Arena *permanent_arena;
	Arena *frame_arena;
	InputQueue input_queue;
} AppState;

Clay_RenderCommandArray app_update_and_render(AppState *app_state, f32 dt,
											  i32 width, i32 height);

#endif
