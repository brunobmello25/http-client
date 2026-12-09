#include "render.h"

void render_push(Arena* arena, RenderState* render_state, RenderCommand command) {
	if(!render_state->first_render_block) {
		render_state->first_render_block = PushStruct(arena, RenderBlock);
	}

	RenderBlock* block = render_state->first_render_block;
	while(block && block->command_count >= ArrayCount(block->commands)) {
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
	if(cmd->type == RC_Text) {
		i32 len = strlen(command.cstr);
		cmd->cstr = PushArray(arena, char, len + 1);
		MemoryCopy(cmd->cstr, command.cstr, len);
		cmd->cstr[len] = '\0';
	}
}

