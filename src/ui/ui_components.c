#include "ui_components.h"
#include "ui_constants.h"

#include "../base/base_arena.h"
#include "../text/text_draw.h"

void TextInput_(UI_TextInputParams params) {
	Text_DrawInfo *draw_info = PushStruct(params.frame_arena, Text_DrawInfo);
	draw_info->text = params.buffer.s;
	draw_info->length = params.buffer.length;
	draw_info->font_size = UI_FONT_SIZE_BODY;
	draw_info->color = UI_TEXT_PRIMARY;

	CLAY(params.id, {
		.backgroundColor = UI_BG_PRIMARY,
		.border = {
			.color = UI_BORDER, .width = CLAY_BORDER_ALL(UI_BORDER_WIDTH)
		},
		.layout = {
			.padding = CLAY_PADDING_ALL(8),
			.sizing = {
				.width = CLAY_SIZING_GROW(),
				.height = CLAY_SIZING_GROW(),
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
