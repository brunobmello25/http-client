#include "app.h"
#include "base/base_arena.h"
#include "base/base_core.h"
#include "base/base_math.h"
#include <string.h>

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
	if(cmd->type == RC_Text) {
		i32 len = strlen(command.cstr);
		cmd->cstr = PushArray(state->render_arena, char, len + 1);
		MemoryCopy(cmd->cstr, command.cstr, len);
		cmd->cstr[len] = '\0';
	}
}

extern APP_LOOP(app_loop) {
	if(!state->is_initialized) {
		state->is_initialized = true;
	}

	i32 padding = 16;
	render_push(state, (RenderCommand){
		.pos = {0, 0},
		.size = {state->window_width, state->window_height},
		.type = RC_Rectangle,
		.color = COLOR32_GRAY,
	});

	render_push(state, (RenderCommand){
		.pos = {padding, padding},
		.size = {state->window_width - 2*padding, state->window_height - 2*padding},
		.type = RC_Rectangle,
		.color = COLOR32_BLACK,
	});

	render_push(state, (RenderCommand){
		.pos = {25, 25},
		.size = {16, 16}, // TODO: não parece 16px aqui
		.type = RC_Text,
		.cstr = "hello",
		.color = COLOR32_WHITE,
		.font_id = FontID_BodyRegular,
	});
}
