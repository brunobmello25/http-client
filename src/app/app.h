#ifndef APP_H
#define APP_H

#include <raylib.h>
#include "../base/base_core.h"
#include "../base/base_arena.h"
#include "../base/base_string.h"

typedef struct {
	Font quicksans_semibold;
	String input_content;
	Arena* permanent_arena;
	Arena* frame_arena;
} AppState;

#define APP_INIT(name) \
	AppState* name(Arena* permanent_arena, Arena* frame_arena)
typedef APP_INIT(app_init_fn);
extern APP_INIT(app_init);

#define APP_SHOULD_LOOP(name) \
	b32 name()
typedef APP_SHOULD_LOOP(app_should_loop_fn);
extern APP_SHOULD_LOOP(app_should_loop);

#define APP_LOOP(name) \
	void name()
typedef APP_LOOP(app_loop_fn);
extern APP_LOOP(app_loop);

#define APP_SET_STATE(name) \
	void name(AppState* state)
typedef APP_SET_STATE(app_set_state_fn);
extern APP_SET_STATE(app_set_state);

#endif
