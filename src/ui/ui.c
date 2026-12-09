#include "ui.h"
#include "app/app.h"
#include "app/app.h"
#include "base/base_math.h"
#include "render/render.h"

static b32 vec2_in_rect(Vec2 vec, Rect rect) {
	return (
		vec.x >= rect.min.x &&
		vec.y >= rect.min.y &&
		vec.x <= rect.max.x &&
		vec.y <= rect.max.y
	);
}

UI_Comm ui_draw_box_(AppState* state, UIBoxParams params) {
	render_push(state->render_arena, &state->render_state, (RenderCommand){
		.type = RC_Rectangle,
		.color = params.background_color,
		.pos = params.rect.min,
		.size = v2sub(params.rect.max, params.rect.min),
	});

	if(params.label.length > 0) {
		render_push(state->render_arena, &state->render_state, (RenderCommand){
			.type = RC_Text,
			.color = params.color,
			.pos = params.rect.min,
			.size = v2(params.font_size, params.font_size),
			.font_id = FontID_BodyRegular,
			.text = params.label,
		});
	}

	UI_Comm comm = {0};

	if(state->input.mouse->pressed && vec2_in_rect(state->input.mouse_pos, params.rect)) {
		comm.clicked = true;
	}

	return comm;
}
