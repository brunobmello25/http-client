#include "app.h"
#include "clay.h"

#include "../base/base_core.h"
#include "../base/base_string.h"
#include "../renderer/font.h"
#include "../ui/ui_constants.h"

typedef struct {
	i32 clicked, hovered;
} UI_Comm;
UI_Comm comm(Clay_ElementId id) {
	UI_Comm result = {0};
	result.hovered = Clay_PointerOver(id);
	result.clicked = result.hovered && Clay_GetPointerState().state ==
										   CLAY_POINTER_DATA_PRESSED_THIS_FRAME;
	return result;
}

void NavbarButton(AppState *s, Clay_String name, UI_Tab tab) {
	Clay_ElementId id = CLAY_SID(name);
	UI_Comm c = comm(id);

	Clay_Color bg = UI_BG_ACTIVE;
	if (s->active_tab == tab)
		bg = UI_BG_ACTIVE_SELECTED;
	else if (c.hovered)
		bg = UI_BG_ACTIVE_HOVERED;

	if (c.clicked) {
		if (s->active_tab != tab)
			s->active_tab = tab;
		else
			s->active_tab = UI_TAB_NONE;
	}

	CLAY(id, { .backgroundColor = bg, .layout = { .padding = CLAY_PADDING_ALL(10) } }) {
		CLAY_TEXT(name, { .textColor = UI_TEXT_PRIMARY, .fontSize = 10 });
	}
}

void TextInput(Clay_ElementId id, Arena *frame_arena, String text, i32 *caret) {
	i32 font_size = UI_FONT_SIZE_BODY;
	i32 text_width = text_measure_width(text.s, text.length, font_size);
	i32 line_height = text_line_height(font_size);

	TextDrawInfo *draw_info = PushStruct(frame_arena, TextDrawInfo);
	*draw_info = (TextDrawInfo){
		.text = text.s,
		.length = text.length,
		.font_size = font_size,
		.color = UI_TEXT_PRIMARY,
		.caret = *caret,
	};

	CLAY(id, {
		.backgroundColor = UI_BG_PRIMARY,
		.border = {
			.color = UI_BORDER, .width = CLAY_BORDER_ALL(UI_BORDER_WIDTH)
		},
		.layout = {
			.sizing = {
				.width = CLAY_SIZING_FIXED(text_width),
				.height = CLAY_SIZING_FIXED(line_height),
			}
		}
	}) {
		CLAY_AUTO_ID({
			.custom = {
				.customData = draw_info,
			},
			.layout = {
				.sizing = {
					.width = CLAY_SIZING_GROW(),
					.height = CLAY_SIZING_GROW(),
				}
			}
		}) {
		}
	}
}

Clay_RenderCommandArray app_update_and_render(AppState *s, f32 dt, i32 width,
											  i32 height) {
	for (InputEvent *e = s->input_queue.first; e; e = e->next) {
		switch (e->kind) {
		case INPUT_EVENT_KEY: {
			if (e->key == INPUT_KEY_LEFT && s->input_caret > 0)
				s->input_caret -= 1;
			if (e->key == INPUT_KEY_RIGHT &&
				s->input_caret < s->input_buffer.length)
				s->input_caret += 1;
			if (e->key == INPUT_KEY_HOME)
				s->input_caret = 0;
			if (e->key == INPUT_KEY_END)
				s->input_caret = s->input_buffer.length;
			if (e->key == INPUT_KEY_BACKSPACE && s->input_caret > 0) {
				string_remove_at(&s->input_buffer, s->input_caret - 1);
				s->input_caret -= 1;
			}
			if (e->key == INPUT_KEY_DELETE &&
				s->input_caret < s->input_buffer.length) {
				string_remove_at(&s->input_buffer, s->input_caret);
				s->input_caret -= 1;
			}
		} break;
		case INPUT_EVENT_CHAR: {
			for (i32 byte_index = 0; byte_index < e->len; byte_index += 1) {
				string_insert_at(s->permanent_arena, &s->input_buffer,
								 s->input_caret, e->bytes[byte_index]);
				s->input_caret += 1;
			}
		} break;
		}
	}

	Clay_Sizing sizing_expand = {
		.width = CLAY_SIZING_GROW(),
		.height = CLAY_SIZING_GROW(),
	};

	Clay_BeginLayout();

	CLAY(CLAY_ID("AppContainer"),
	{
		.backgroundColor = UI_BG_PRIMARY,
		.layout = { .sizing = sizing_expand, .layoutDirection = CLAY_TOP_TO_BOTTOM },
	}) {
		CLAY(CLAY_ID("TopBar"), { 
				.layout = { 
					.sizing = { .width = CLAY_SIZING_GROW(), .height = CLAY_SIZING_FIT(), }, 
					.padding=CLAY_PADDING_ALL(8),
				}, 
				.border = { .color = UI_BORDER, .width = {.bottom = 2} }
			}) {
			CLAY_TEXT(CLAY_STRING("HTTP Client"),
			{
				.fontSize = 16,
				.textColor = UI_TEXT_PRIMARY,
			});
		}

		CLAY(CLAY_ID("MainContainer"),
		{
			.layout = { .sizing = sizing_expand },
			.backgroundColor = UI_BG_SECONDARY,
		}) {
			CLAY(CLAY_ID("NavBar"),
			{
				.backgroundColor = UI_BG_SECONDARY,
				.layout = {
					.childGap = 8,
					.sizing = { .width = CLAY_SIZING_FIT(), .height = CLAY_SIZING_GROW() },
					.layoutDirection = CLAY_TOP_TO_BOTTOM,
					.padding = CLAY_PADDING_ALL(8),
					.childAlignment = {
						.x = CLAY_ALIGN_X_CENTER,
					},
				},
				.border = {
				.color=UI_BORDER,
				.width={ .right = UI_BORDER_WIDTH },
				},
			}) {
				NavbarButton(s, CLAY_STRING("Requests"), UI_TAB_REQUESTS);

				NavbarButton(s, CLAY_STRING("Environments"),
							 UI_TAB_ENVIRONMENTS);
			}

			CLAY(CLAY_ID("MainContent"),
			{
				.layout = { .sizing = sizing_expand, },
				.backgroundColor = UI_BG_SECONDARY,
			}) {
				switch (s->active_tab) {
				case UI_TAB_NONE:
					break;
				case UI_TAB_REQUESTS: {
					TextInput(CLAY_ID("input-teste"), s->frame_arena,
							  s->input_buffer, &s->input_caret);
				} break;
				case UI_TAB_ENVIRONMENTS: {
					CLAY_TEXT(
					CLAY_STRING("environments"), { .fontSize = 16, .textColor = UI_TEXT_PRIMARY });
				} break;
				}
			}
		}
	}

	Clay_RenderCommandArray render_commands = Clay_EndLayout(dt);
	return render_commands;
}
