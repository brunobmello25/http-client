#include "render.h"

void render_push(RenderState* render_state, RenderCommand command) {
	Arena* arena = render_state->arena;

	if(!render_state->first_render_block) {
		render_state->first_render_block = PushStruct(arena, RenderBlock);
	}

	RenderBlock* block = render_state->first_render_block;
	while(block->command_count >= ArrayCount(block->commands) && block->next_block) {
		block = block->next_block;
	}
	Assert(block);
	if(!block) return;

	if(block->command_count >= ArrayCount(block->commands)) {
		RenderBlock* new_block = PushStruct(arena, RenderBlock);
		block->next_block = new_block;
		block = new_block;
	}

	RenderCommand* cmd = block->commands + block->command_count++;
	*cmd = command;
}

