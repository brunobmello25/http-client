#include "ui_components.h"

#include "../base/base_string.h"
#include "ui_constants.h"

Clay_String clay_string_from_string(String string) {
	Clay_String result = { 0 };
	result.isStaticallyAllocated = false;
	result.length = string.length;
	result.chars = string.s;
	return result;
}

void TextInput_(UI_TextInputParams params) {
	Clay_ElementId id = CLAY_SID(params.id);

	Clay_PointerData pointer = Clay_GetPointerState();

	if (pointer.state == CLAY_POINTER_DATA_PRESSED_THIS_FRAME) {
		*params.focused = Clay_PointerOver(id);
	}

	CLAY(id,
	{ .backgroundColor = UI_BG_PRIMARY,
		.border = { .color = UI_BORDER, .width = CLAY_BORDER_ALL(UI_BORDER_WIDTH) },
		.layout = { .padding = CLAY_PADDING_ALL(8),
			.sizing = { .width = CLAY_SIZING_FIT(), .height = CLAY_SIZING_FIT() } } }) {
		CLAY_TEXT(
		clay_string_from_string(params.buffer), { .fontSize = 16, .textColor = { 0, 0, 0, 255 } });

		// draw cursor
		if (*params.focused) {
			CLAY_AUTO_ID({
					.layout={
						.sizing = {
							.width = CLAY_SIZING_FIXED(1),
							.height = CLAY_SIZING_PERCENT(0.8),
						},
					},
				.backgroundColor.a = 255,
				.floating = {
					.attachTo = CLAY_ATTACH_TO_PARENT,
					.attachPoints = {
						.element = CLAY_ATTACH_POINT_LEFT_CENTER,
						.parent = CLAY_ATTACH_POINT_LEFT_CENTER,
					}
				},
			}) {
			}
		}
	}
}
