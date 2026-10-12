#include "ui_components.h"
#include "ui_constants.h"

#include "../base/base_arena.h"
#include "../renderer/render_font.h"
#include "../text/text_draw.h"

void TextInput_(UI_TextInputParams params) {
	i32 font_size = params.font_size ? params.font_size : UI_FONT_SIZE_BODY;

	i32 text_width =
		text_measure_width(params.buffer.s, params.buffer.length, font_size);
	i32 line_height = text_line_height(font_size);

	Text_DrawInfo *draw_info = PushStruct(params.frame_arena, Text_DrawInfo);
	draw_info->text = params.buffer.s;
	draw_info->length = params.buffer.length;
	draw_info->font_size = font_size;
	draw_info->color = UI_TEXT_PRIMARY;
	draw_info->caret = 2;

	CLAY(params.id, {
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
