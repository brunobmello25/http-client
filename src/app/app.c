#include <stdio.h>

#include "app.h"
#include "base/base_arena.h"
#include "base/base_core.h"
#include "base/base_string.h"
#include "base/base_math.h"
#include "input/input.h"
#include "render/render.h"
#include "ui/ui.h"

extern APP_LOOP(app_loop) {
	if(!state->is_initialized) {
		state->render = PushStruct(state->permanent_arena, RenderState);
		state->render->arena = state->render_arena;

		state->is_initialized = true;
	}

	// TODO: dont like doing these attributions here. could figure out a way to just pass state to ui_begin and do this inside there
	state->ui_context.input = &state->input;
	state->ui_context.render = state->render;
	state->ui_context.platform = &state->platform;

	{
		ui_begin(&state->ui_context);

		const char* inputid = "input";
		b32 url_input_focused = ui_key_from_string(inputid) == state->ui_context.focus_key;

#if ENABLE_HACKY
		if(url_input_focused) {
			for(i32 i = 0; i < state->input.text_count; i++) {
				i32 cp = state->input.text[i];
				if(cp > 127) continue;

				if(state->url_len < ArrayCount(state->url_buf)) {
					state->url_buf[state->url_len++] = state->input.text[i];
				}
			}

			if(state->url_len > 0 && (state->input.keys[Key_Backspace].pressed || state->input.keys[Key_Backspace].repeated)) {
				state->url_len--;
			}
		}
#endif

		if(ui_box("banana", .background_color = COLOR32_BLUE,
					   .background_color_hover = COLOR32_CYAN,
					   .color = COLOR32_WHITE,
					   .font_size = 16,
					   .label = strlit("banana"),
					   .rect = r2(200, 200, 200, 200)).clicked) {
			printf("banana!\n");
		}

		String input_text = string_from_len_and_cap((u8*)state->url_buf, state->url_len, ArrayCount(state->url_buf));
		f32 font_size = 16;
		Rect rect = {
			.min = v2(0,0),
			.max = v2(state->window_width, 25),
		};
		ui_box(inputid,
			.background_color = COLOR32_CREAM,
			.background_color_focus = COLOR32_WHITE,
			.color = COLOR32_BLACK,
			.font_size = font_size,
			.label = input_text,
			.rect = rect,
		);

		ui_end();
	}
}

#include "render/render.c"
#include "ui/ui.c"
