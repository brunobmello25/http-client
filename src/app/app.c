#include "app.h"
#include "../base/base_core.h"

#ifdef HOT_RELOAD
#define CLAY_IMPLEMENTATION
#endif
#include "clay.h"

#define UI_FONT 0

static const Clay_Color UI_BG = {200, 0, 200, 255};

Clay_RenderCommandArray app_update_and_render(AppState *app_state, f32 dt,
											  i32 width, i32 height) {
	Clay_Sizing layout_expand = {
		.width = CLAY_SIZING_GROW(),
		.height = CLAY_SIZING_GROW(),
	};

	Clay_BeginLayout();

	CLAY(CLAY_ID("AppContainer"),
		 {.backgroundColor = UI_BG, .layout = {.sizing = layout_expand}}) {}

	Clay_RenderCommandArray render_commands = Clay_EndLayout(dt);
	return render_commands;
}
