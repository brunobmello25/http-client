#include "app.h"
#include "base/base_core.h"
#include "base/base_string.h"
#include "render/render.h"
#include "base/base_math.h"
#include "ui/ui.h"

extern APP_LOOP(app_loop) {
	if(!state->is_initialized) {
		state->is_initialized = true;
	}

	i32 padding = 16;
	render_push(state->render_arena, &state->render_state, (RenderCommand){
		.pos = {0, 0},
		.size = {state->window_width, state->window_height},
		.type = RC_Rectangle,
		.color = COLOR32_GRAY,
	});

	render_push(state->render_arena, &state->render_state, (RenderCommand){
		.pos = {padding, padding},
		.size = {state->window_width - 2*padding, state->window_height - 2*padding},
		.type = RC_Rectangle,
		.color = COLOR32_BLACK,
	});

	render_push(state->render_arena, &state->render_state, (RenderCommand){
		.pos = {25, 25},
		.size = {16, 16}, // TODO: não parece 16px aqui
		.type = RC_Text,
		.text = strlit("hello"),
		.color = COLOR32_WHITE,
		.font_id = FontID_BodyRegular,
	});
}

#include "render/render.c"
#include "ui/ui.c"
