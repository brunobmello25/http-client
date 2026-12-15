#include "ui.h"
#include "base/base_math.h"
#include "input/input.h"
#include "render/render.h"

static UI_Context* ctx;

void ui_begin(UI_Context *c) {
	ctx = c;

	ctx->hover_key_prev = ctx->hover_key;
	ctx->hover_key = 0;
}

void ui_end(void) {
	if(ctx->input->mouse[MouseBtn_Left].pressed && ctx->capture_key == 0) {
		ctx->focus_key = 0;
	}

	if(ctx->input->mouse[MouseBtn_Left].released) ctx->capture_key = 0;
}

static b32 vec2_in_rect(Vec2 vec, Rect rect) {
	return (
		vec.x >= rect.min.x &&
		vec.y >= rect.min.y &&
		vec.x <= rect.max.x &&
		vec.y <= rect.max.y
	);
}

UI_Comm ui_box_(const char*id, UI_BoxParams params) {
	UI_Key key = ui_key_from_string(id);
	ButtonState mouse_left = ctx->input->mouse[MouseBtn_Left];
	b32 mouse_inside = vec2_in_rect(ctx->input->mouse_pos, params.rect);

	if(mouse_inside) ctx->hover_key = key;

	b32 is_hovered = (ctx->hover_key_prev == key) && (!ctx->capture_key || ctx->capture_key == key);
	if(is_hovered && mouse_left.pressed) {
		ctx->capture_key = key;
		ctx->focus_key = key;
	}

	b32 is_captured = (ctx->capture_key == key);

	UI_Comm comm = {
		.hovered = is_hovered,
		.held    = is_captured && mouse_left.down,
		.clicked = is_captured && is_hovered && mouse_left.released,
		.focused = (ctx->focus_key == key),
	};

	Color32 background_color = params.background_color;
	if(comm.focused && !coloreq(params.background_color_focus, COLOR32_ZERO)) {
		background_color = params.background_color_focus;
	}
	else if(comm.hovered && !coloreq(params.background_color_hover, COLOR32_ZERO)) {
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
		hash ^= (u8)id[i];
		hash *= 1099511628211ull;
	}
	return hash;
}
