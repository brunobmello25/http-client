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

	render_push(state, (RenderCommand){
		.pos = {25, 25},
		.size = {16, 16}, // TODO: não parece 16px aqui
		.type = RC_Text,
		.cstr = "hello",
		.color = COLOR32_WHITE,
		.font_id = FontID_BodyRegular,
	});
}
