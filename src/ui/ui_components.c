#include "ui_components.h"

#include "../base/base_string.h"

void TextInput_(UI_TextInputParams params) {
	Clay_ElementId id = CLAY_SID(params.id);

	char *cstr = PushArray(params.frame_arena, char, params.buffer.capacity);
	string_to_cstr(params.buffer, cstr, params.buffer.capacity);

	CLAY(id, {}) {
		CLAY_TEXT(CLAY_STRING(cstr));
	}
}
