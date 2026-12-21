#include <stdio.h>

#include "app.h"
#include "base/base_arena.h"
#include "base/base_core.h"
#include "base/base_string.h"
#include "base/base_math.h"
#include "render/render.h"
#include "ui/ui.h"

extern APP_LOOP(app_loop) {
	if(!state->is_initialized) {
		state->render = PushStruct(state->permanent_arena, RenderState);
		state->render->arena = state->render_arena;

		state->is_initialized = true;

		state->url_edit.data = (u8*)state->url_buf;
		state->url_edit.cap = ArrayCount(state->url_buf);
		state->url_edit.len = state->url_edit.cursor = state->url_edit.mark = 0;

		MemoryCopy(state->url_edit.data, (const void*)("abcdefgh"), 8);
		state->url_edit.len = 8;
		state->url_edit.cursor = 2;
		state->url_edit.mark = 5;
	}

	// TODO: dont like doing these attributions here. could figure out a way to just pass state to ui_begin and do this inside there
	state->ui_context.input = &state->input;
	state->ui_context.render = state->render;
	state->ui_context.platform = &state->platform;

	{
		ui_begin(&state->ui_context);

		const char* inputid = "input";
		state->ui_context.focus_key = ui_key_from_string(inputid);

		if(ui_box("banana", .background_color = COLOR32_BLUE,
					   .background_color_hover = COLOR32_CYAN,
					   .color = COLOR32_WHITE,
					   .font_size = 16,
					   .label = strlit("banana"),
					   .rect = r2(200, 200, 200, 200)).clicked) {
			printf("banana!\n");
		}

		f32 font_size = 32;
		Rect rect = {
			.min = v2(0,0),
			.max = v2(state->window_width, Max(25, font_size+2)),
		};
		ui_box(inputid,
			.background_color = COLOR32_CREAM,
			.background_color_focus = COLOR32_WHITE,
			.color = COLOR32_BLACK,
			.font_size = font_size,
			.rect = rect,
			.edit = &state->url_edit,
		);

		ui_end();
	}
}

#include "render/render.c"
#include "ui/ui.c"
