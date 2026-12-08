#include "app.h"
#include "base/base_arena.h"
#include "base/base_core.h"
#include "base/base_math.h"

void render_begin(AppState* state) {
	state->render_state.first_render_block = 0;
}

void render_push(AppState* state, RenderCommand command) {
	RenderState* render = &state->render_state;

	if(!state->render_state.first_render_block) {
		render->first_render_block = PushStruct(state->render_arena, RenderBlock);
	}

	RenderBlock* block = render->first_render_block;
	while(block && block->command_count >= ArrayCount(block->commands)) {
		block = block->next_block;
	}
	Assert(block);
	if(!block) return;

	RenderCommand* cmd = block->commands + block->command_count++;
	*cmd = command;
}

extern APP_LOOP(app_loop) {
	if(!state->is_initialized) {
		state->is_initialized = true;
	}

	render_push(state, (RenderCommand){
		.pos = {10, 10},
		.size = {80, 80},
		.type = RC_Rectangle,
		.color = COLOR32_RED,
	});

	render_push(state, (RenderCommand){
		.pos = {20, 20},
		.size = {50, 50},
		.type = RC_Rectangle,
		.color = COLOR32_BLUE,
	});
}
