#include <stdio.h>

#include "app.h"
#include "base/base_arena.h"
#include "base/base_string.h"
#include "base/base_math.h"
#include "render/render.h"
#include "ui/ui.h"

extern APP_LOOP(app_loop) {
	if(!state->is_initialized) {
		state->render = PushStruct(state->permanent_arena, RenderState);
		state->render->arena = state->render_arena;

		state->is_initialized = true;
	}

	state->ui_context.input = &state->input;
	state->ui_context.render = state->render;

	{
		ui_begin(&state->ui_context);

		if(ui_box("banana", .background_color = COLOR32_BLUE,
					   .background_color_hover = COLOR32_CYAN,
					   .color = COLOR32_WHITE,
					   .font_size = 16,
					   .label = strlit("banana"),
					   .rect = r2(200, 200, 200, 200)).clicked) {
			printf("banana!\n");
		}

		ui_end();
	}
}

#include "render/render.c"
#include "ui/ui.c"
