#include "ui.h"
#include "base/base_core.h"
#include "base/base_math.h"
#include "base/base_string.h"
#include "base/base_utf8.h"
#include "input/input.h"
#include "render/render.h"

static UI_Context* ctx;

static Color32 SELECTION_COLOR = {135, 135, 255, 255};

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

static u64 ui_text_edit_index_from_x(UI_TextEdit* edit, String text, f32 target_x, i32 font_id, f32 font_size) {
	u64 best = text.length;
	u64 prev_i = 0;
	f32 prev_w = 0;
	for(u64 i = 1; i <= text.length; i++) {
		if(!utf8_is_boundary(text, i)) continue;

		String prefix = string_from_len_and_cap(text.data, i, text.capacity);
		f32 w = ctx->platform->measure_text(ctx->render->arena, font_id, prefix, font_size).x;

		if(w >= target_x) {
			best = (target_x - prev_w < w - target_x) ? prev_i : i;
			break;
		}

		prev_i = i;
		prev_w = w;
	}

	return best;
}

static void ui_text_edit_delete_range(UI_TextEdit* edit, u64 start, u64 end) {
	if(start >= end) { return; }

	u64 range_len = end - start;

	MemoryMove(edit->data + start, edit->data + end, range_len);
	edit->len -= range_len;
}

static void ui_text_edit_update(UI_TextEdit* edit, AppInput* input) {
	ButtonState key;
	u64 start = Min(edit->cursor, edit->mark);
	u64 end = Max(edit->cursor, edit->mark);

	for(i32 i = 0; i < input->text_count; i++) {
		u32 cp = input->text[i];
		u8 encoded[4];
		u64 n = utf8_encode(cp, encoded);
		if(n == 0 || edit->len + n > edit->cap) continue;

		MemoryMove(edit->data + edit->cursor + n, edit->data + edit->cursor, edit->len - edit->cursor);
		MemoryCopy(edit->data + edit->cursor, encoded, n);
		edit->cursor += n;
		edit->mark += n;
		edit->len += n;
	}

	key = input->keys[Key_Backspace];
	if(edit->cursor > 0 && (key.pressed || key.repeated)) {
		u64 amount = start != end ? end - start : 1;
		u64 amount_to_move = edit->len - end;

		// TODO: unificar esses dois blocos aqui
		if(amount > 1) {
			Assert(amount == 1);
			MemoryMove(edit->data + start, edit->data + end, amount_to_move);
			edit->cursor = edit->mark = start;
			edit->len -= amount;
		}
		else {
			MemoryMove(edit->data + edit->cursor - 1, edit->data + edit->cursor, amount_to_move);
			edit->len -= amount;
			edit->cursor--;
			edit->mark = edit->cursor;
		}
	}

	key = input->keys[Key_Delete];
	if(edit->cursor < edit->len && (key.pressed || key.repeated)) {
		u64 amount = start != end ? end - start : 1;

		// TODO: unificar esses dois blocos aqui
		if(amount > 1) {
			u64 amount_to_move = edit->len - end;
			MemoryMove(edit->data + start, edit->data + end, amount_to_move);
			edit->len -= amount;
			edit->mark = edit->cursor = start;
		} else {
			Assert(amount == 1);
			u64 amount_to_move = edit->len - end - 1;
			MemoryMove(edit->data + start, edit->data + start + 1, amount_to_move);
			edit->len -= 1;
			edit->mark = edit->cursor = start;
		}
	}


	key = input->keys[Key_Left];
	if(edit->cursor > 0 && (key.pressed || key.repeated)) {
		edit->cursor--;

		if(!input->mods.shift) {
			edit->mark = edit->cursor;
		}
	}

	key = input->keys[Key_Right];
	if(edit->cursor < edit->len && (key.pressed || key.repeated)) {
		edit->cursor++;

		if(!input->mods.shift) {
			edit->mark = edit->cursor;
		}
	}

	key = input->keys[Key_Home];
	if(key.pressed || key.repeated) {
		edit->cursor = 0;
		if(!input->mods.shift) {
			edit->mark = edit->cursor;
		}
	}

	key = input->keys[Key_End];
	if(key.pressed || key.repeated) {
		edit->cursor = edit->len;
		if(!input->mods.shift) {
			edit->mark = edit->cursor;
		}
	}

	key = input->keys[Key_A];
	if((key.pressed || key.repeated) && input->mods.Ctrl) {
		edit->cursor = edit->len;
		edit->mark = 0;
	}
}

UI_Comm ui_box_(const char*id, UI_BoxParams params) {
	UI_Key key = ui_key_from_string(id);
	ButtonState mouse_left = ctx->input->mouse[MouseBtn_Left];
	b32 mouse_inside = vec2_in_rect(ctx->input->mouse_pos, params.rect);
	UI_TextEdit* edit = params.edit;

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

	if(edit && comm.focused) {
		String text = string_from_len_and_cap(edit->data, edit->len, edit->cap);
		f32 target_x = ctx->input->mouse_pos.x - params.rect.min.x;

		if(mouse_inside && mouse_left.pressed) {
			edit->cursor = edit->mark = ui_text_edit_index_from_x(edit, text, target_x, params.font_id, params.font_size);
		} else if(comm.held) {
			edit->cursor = ui_text_edit_index_from_x(edit, text, target_x, params.font_id, params.font_size);
		}

		ui_text_edit_update(edit, ctx->input);
	}

	// draw base box
	render_rect(ctx->render, background_color, params.rect.min, v2sub(params.rect.max, params.rect.min));

	// draw label text
	if(params.label.length > 0) {
		render_text(ctx->render, params.color, params.rect.min, params.font_size, params.font_id, params.label);
	}

	// draw text selection rect
	if(edit && comm.focused && edit->mark != edit->cursor) {
		String text = string_from_len_and_cap(edit->data, edit->len, edit->cap);

		u64 start = Min(edit->mark, edit->cursor);
		u64 end = Max(edit->mark, edit->cursor);

		String pre_start = substring(text, 0, start);
		String pre_end = substring(text, 0, end);

		f32 x0 = ctx->platform->measure_text(ctx->render->arena, params.font_id, pre_start, params.font_size).x;
		f32 x1 = ctx->platform->measure_text(ctx->render->arena, params.font_id, pre_end, params.font_size).x;

		render_rect(ctx->render, SELECTION_COLOR, v2(params.rect.min.x + x0, params.rect.min.y), v2(x1 - x0, params.font_size));
	}

	// draw text_edit's text and selection rect
	if(edit && edit->len > 0) {
		String text = string_from_len_and_cap(edit->data, edit->len, edit->cap);

		render_text(ctx->render, params.color, params.rect.min, params.font_size, params.font_id, text);
	}

	// draw cursor
	if(edit && comm.focused) {
		String prefix = string_from_len_and_cap(edit->data, edit->cursor, edit->cap);
		Vec2 prefix_size = ctx->platform->measure_text(ctx->render->arena, params.font_id, prefix, params.font_size);

		render_rect(ctx->render, params.color, v2(params.rect.min.x + prefix_size.x, params.rect.min.y), v2(1, params.font_size));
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
