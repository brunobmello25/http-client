#include "app.h"
#include "../base/base_core.h"
#include "clay.h"

#define UI_FONT 0

static const Clay_Color UI_BG_PRIMARY = { 255, 255, 255, 255 };
static const Clay_Color UI_BG_SECONDARY = { 245, 246, 248, 255 };
static const Clay_Color UI_BORDER = { 221, 225, 231, 255 };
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
					.padding=CLAY_PADDING_ALL(2),
				}, 
				.border = { .color = UI_BORDER, .width = {.bottom = 2} }
			}) {
			CLAY_TEXT(CLAY_STRING("HTTP Client"),
			{
				.fontSize = 16,
				.textColor = UI_TEXT_PRIMARY,
			});
		}

		CLAY(CLAY_ID("MainContainer"), { .backgroundColor = { 255, 0, 0, 0 } }) {
			CLAY(CLAY_ID("NavBar"), { .layout = { .layoutDirection = CLAY_TOP_TO_BOTTOM } }) {
				CLAY_TEXT(CLAY_STRING("Requests"), { .fontSize = 12 });
			}
		}
	}

	Clay_RenderCommandArray render_commands = Clay_EndLayout(dt);
	return render_commands;
}
