#ifndef APP_H
#define APP_H

#include "base/base_arena.h"
#include "ui/ui.h"

#include <raylib.h>

typedef struct {
	Arena* permanent_arena;
	Arena* frame_arena;
	UI* ui;
} AppState;

#define APP_INIT(name) \
	AppState* name(Arena* permanent_arena, Arena* frame_arena)
typedef APP_INIT(app_init_fn);
extern APP_INIT(app_init);

#define APP_LOOP(name) \
	void name()
typedef APP_LOOP(app_loop_fn);
extern APP_LOOP(app_loop);

#define APP_SET_STATE(name) \
	void name(AppState* state)
typedef APP_SET_STATE(app_set_state_fn);
extern APP_SET_STATE(app_set_state);

#endif
