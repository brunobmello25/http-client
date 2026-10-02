#include "app.h"
#include "../base/base_core.h"
#include "clay.h"

#define UI_FONT 0

static const Clay_Color UI_BG_PRIMARY = { 255, 255, 255, 255 };
static const Clay_Color UI_BG_SECONDARY = { 221, 225, 231, 255 };
static const Clay_Color UI_TEXT_PRIMARY = { 23, 26, 33, 255 };

Clay_RenderCommandArray app_update_and_render(AppState *app_state, f32 dt, i32 width, i32 height) {
	Clay_Sizing layout_expand = {
		.width = CLAY_SIZING_GROW(),
		.height = CLAY_SIZING_GROW(),
	};

	Clay_BeginLayout();

	CLAY(CLAY_ID("AppContainer"),
	{
		.backgroundColor = UI_BG_PRIMARY,
		.layout = { .sizing = layout_expand },
	}) {
		CLAY(CLAY_ID("TopBar"), { 
				.layout = { 
					.sizing = { .width = CLAY_SIZING_GROW(), .height = CLAY_SIZING_FIT(), }, 
				}, 
				.border = { .color = UI_BG_SECONDARY, .width = {.bottom = 4} }
			}) {
			CLAY_TEXT(CLAY_STRING("HTTP Client"),
			{
				.fontSize = 16,
				.textColor = UI_TEXT_PRIMARY,
			});
		}
	}

	Clay_RenderCommandArray render_commands = Clay_EndLayout(dt);
	return render_commands;
}
