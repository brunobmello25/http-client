#include "app.h"
#include "base/base_arena.h"
#include "base/base_string.h"

#include "ui/ui.h"

static AppState* s;

extern APP_SET_STATE(app_set_state) {
	s = state;
}

extern APP_INIT(app_init) {
	AppState* state = PushStruct(permanent_arena, AppState);
	state->permanent_arena = permanent_arena;
	state->frame_arena = frame_arena;

	state->ui = UI_Init(state->permanent_arena);

	s = state;
	return state;
}

extern APP_LOOP(app_loop) {
	BeginDrawing();
	ClearBackground(PURPLE);
	UI_BeginFrame(s->ui);

	{ // ROOT
		UI_PushParent(UI_BoxMake("container", .flags = UI_BoxFlag_DrawBackground | UI_BoxFlag_DrawBorder,
								 .size = {UI_Grow(1), UI_Grow(1)},
								 .child_axis=UI_Axis2_Y,
								 .padding = 8,
								 .border_thickness = 2,
								 .border_color = RED));

		{ // TOP BAR
			UI_BoxMake("topbar", .flags = UI_BoxFlag_DrawBackground | UI_BoxFlag_DrawBorder | UI_BoxFlag_DrawText,
								 .text = string_from_lit("Hello, World!"),
								 .size  = {UI_Grow(1), UI_Px(48)},
								 .padding = 8,
								 .border_thickness = 2,
								 .border_color=BLUE);
		}
		{ // CONTENT
			UI_PushParent(UI_BoxMake("content", .flags = UI_BoxFlag_DrawBackground | UI_BoxFlag_DrawBorder,
												.size = {UI_Grow(1), UI_Grow(1)},
									 			.padding = 8,
												.child_gap = 8,
									 			.border_color= GREEN));
			{ // SIDEBAR
				UI_PushParent(UI_BoxMake("sidebar", .flags = UI_BoxFlag_DrawBackground | UI_BoxFlag_DrawBorder | UI_BoxFlag_Clip,
									  .size = {UI_Percentage(0.2), UI_Grow(1)},
									  .padding = 8,
									  .border_thickness = 2,
									  .child_axis = UI_Axis2_Y,
									  .child_gap = 8,
									  .border_color = YELLOW));
					UI_BoxMake("sidebar-item1", .flags = UI_BoxFlag_DrawBackground | UI_BoxFlag_DrawBorder | UI_BoxFlag_DrawText,
												.size = {UI_Text(), UI_Text()},
												.text = string_from_lit("texto"),
												.border_thickness = 2,
												.border_color = MAGENTA,
												.padding = 8);

					UI_BoxMake("button-1", .flags = UI_BoxFlag_DrawBackground | UI_BoxFlag_DrawBorder |
													UI_BoxFlag_Clickable | UI_BoxFlag_DrawText | UI_BoxFlag_HotAnimation | UI_BoxFlag_ActiveAnimation,
										   .size = {UI_Text(), UI_Text()},
										   .text = string_from_lit("click me!"),
										   .border_thickness = 1,
										   .border_color = WHITE,
										   .padding = 4);

					UI_PushParent(UI_BoxMake("fit-parent", .flags = UI_BoxFlag_DrawBackground | UI_BoxFlag_DrawBorder,
														   .size = {UI_Fit(), UI_Fit()},
														   .padding = 4,
														   .border_thickness = 1,
														   .child_gap = 4,
														   .border_color = YELLOW));

						UI_BoxMake("fit-child-1", .flags = UI_BoxFlag_DrawBackground | UI_BoxFlag_DrawBorder,
												  .size = {UI_Px(40), UI_Px(20)},
												  .border_color = WHITE,
												  .border_thickness = 1);
						UI_BoxMake("fit-child-2", .flags = UI_BoxFlag_DrawBackground | UI_BoxFlag_DrawBorder,
												  .size = {UI_Px(60), UI_Px(20)},
												  .border_color = WHITE,
												  .border_thickness = 1);

					UI_PopParent();
				UI_PopParent();
			}
			{ // MAIN
				UI_PushParent(UI_BoxMake("main", .flags = UI_BoxFlag_DrawBackground | UI_BoxFlag_DrawBorder | UI_BoxFlag_Clip,
												 .size = {UI_Grow(1), UI_Grow(1)},
												 .padding = 8,
												 .border_thickness = 2,
												 .border_color = PURPLE));

					UI_BoxMake("child1",
							   .flags = UI_BoxFlag_DrawBackground | UI_BoxFlag_DrawBorder,
							   .size = {UI_Px(1000.0f), UI_Px(1000.0f)},
							   .padding = 8,
							   .border_thickness = 2,
							   .border_color = PINK);

				UI_PopParent();
			}

			UI_PopParent();
		}

		UI_PopParent();
	}

	UI_EndFrame();
	EndDrawing();

	ArenaClear(s->frame_arena);
}

#include "ui/ui.c"
