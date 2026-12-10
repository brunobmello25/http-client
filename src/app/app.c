#include "app.h"
#include "base/base_string.h"
#include "base/base_math.h"
#include "ui/ui.h"

extern APP_LOOP(app_loop) {
	if(!state->is_initialized) {
		state->is_initialized = true;
	}

	ui_draw_box(state,
				.background_color = COLOR32_BLUE,
				.color = COLOR32_WHITE,
				.font_size = 16,
				.label = strlit("banana"),
				.rect = r2(0, 0, state->window_width, state->window_height));
}

#include "render/render.c"
#include "ui/ui.c"
