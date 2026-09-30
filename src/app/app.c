#include "app.h"
#include "../base/base_core.h"
#include "clay.h"

Clay_RenderCommandArray app_update_and_render(AppState *app_state, f32 dt,
											  i32 width, i32 height) {

	Clay_Sizing layout_expand = {
		.width = CLAY_SIZING_GROW(),
		.height = CLAY_SIZING_GROW(),
	};
	Clay_Color gray_background = {90, 90, 90, 255};

	Clay_BeginLayout();
	CLAY(CLAY_ID("OuterContainer"),
		 {.backgroundColor = {43, 41, 51, 255},
		  .layout = {.childGap = 16,
					 .padding = {16, 16, 16, 16},
					 .layoutDirection = CLAY_TOP_TO_BOTTOM,
					 .sizing = layout_expand}}) {
		CLAY(CLAY_ID("HeaderBar"),
			 {.backgroundColor = gray_background,
			  .cornerRadius = CLAY_CORNER_RADIUS(8),
			  .layout = {.sizing = {
							 .width = CLAY_SIZING_GROW(),
							 .height = CLAY_SIZING_FIXED(60),
						 }}}) {}

		CLAY(CLAY_ID("LowerContent"),
			 {.layout = {.childGap = 16, .sizing = layout_expand}}) {
			CLAY(CLAY_ID("Sidebar"),
				 {.backgroundColor = gray_background,
				  .cornerRadius = CLAY_CORNER_RADIUS(8),
				  .layout = {.sizing = {
								 .width = CLAY_SIZING_FIXED(250),
								 .height = CLAY_SIZING_GROW(),
							 }}}) {}

			CLAY(CLAY_ID("MainContent"),
				 {.backgroundColor = gray_background,
				  .cornerRadius = CLAY_CORNER_RADIUS(8),
				  .layout = {.sizing = layout_expand}}) {
				CLAY_TEXT(CLAY_STRING("banana"),
						  {.fontSize = 48, .textColor = {255, 255, 255, 255}});
			}
		}
	}
	Clay_RenderCommandArray render_commands = Clay_EndLayout(dt);
	return render_commands;
}
