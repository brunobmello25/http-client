#include "ui.h"
#include "base/base_math.h"
#include "input/input.h"
#include "render/render.h"

static UI_Context* ctx;

void ui_begin(UI_Context *c) {
	ctx = c;
	ctx->hot_key = 0;
}

static b32 vec2_in_rect(Vec2 vec, Rect rect) {
	return (
		vec.x >= rect.min.x &&
		vec.y >= rect.min.y &&
		vec.x <= rect.max.x &&
		vec.y <= rect.max.y
	);
}

UI_Comm ui_box_(const char*id, UIBoxParams params) {
	UI_Key key = ui_key_from_string(id);
	b32 inside = vec2_in_rect(ctx->input->mouse_pos, params.rect);
	ButtonState mouseleft = ctx->input->mouse[MouseBtn_Left];

	UI_Comm comm = {0};

	if(inside) ctx->hot_key = key;

	if(inside && mouseleft.pressed) {
		ctx->active_key = key;
		comm.clicked = true;
	}

	if(mouseleft.released) ctx->active_key = 0;

	// TODO: understand this better
	comm.hovered = (ctx->hot_key == key);
	comm.pressed = (ctx->active_key == key);

	Color32 background_color = params.background_color;
	if(comm.hovered && !coloreq(params.background_color_hover, COLOR32_ZERO)) {
		background_color = params.background_color_hover;
	}

	render_push(ctx->render, (RenderCommand){
		.type = RC_Rectangle,
		.color = background_color,
		.pos = params.rect.min,
		.size = v2sub(params.rect.max, params.rect.min),
	});

	if(params.label.length > 0) {
		render_push(ctx->render, (RenderCommand){
			.type = RC_Text,
			.color = params.color,
			.pos = params.rect.min,
			.size = v2(params.font_size, params.font_size),
			.font_id = FontID_BodyRegular,
			.text = params.label,
		});
	}

	return comm;
}

UI_Key ui_key_from_string(const char* id) {
	u64 hash = 14695981039346656037ull; // FNV-1a
	u64 len = strlen(id);
	for(u64 i = 0; i < len; i++) {
		hash ^= id[i];
		hash *= 1099511628211ull;
	}
	return hash;
}
