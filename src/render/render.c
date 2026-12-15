#include "render.h"
#include "base/base_math.h"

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

void render_rect(RenderState* state, Color32 color, Vec2 pos, Vec2 size) {
	render_push(state, (RenderCommand){
		.type = RC_Rectangle,
		.color = color,
		.pos = pos,
		.size = size,
	});
}

void render_text(RenderState* s, Color32 color, Vec2 pos, f32 font_size, FontID fontid, String text) {
	render_push(s, (RenderCommand){
		.type = RC_Text,
		.color = color,
		.pos = pos,
		.size = v2(font_size, font_size),
		.font_id = fontid,
		.text = text,
	});
}
