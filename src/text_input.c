#include <raylib.h>

#include "text_input.h"
#include "./base/base_arr.h"

TextInput text_input_init() {
	/* Lines lines = {0}; */
	/* arr_init(&lines, 1000); */

	TextBuffer buffer = {0};
	arr_init(&buffer, 1024 * 1000);

	TextInput result = {0};
	result.buffer = buffer;
	/* result.lines = lines; */
	return result;
}

void text_input_insert_codepoint_at_caret(TextInput *text_input, i32 codepoint, u64 caret) {
	TextBuffer* buffer = &text_input->buffer;

	if(caret > buffer->length) {
		caret = buffer->length;
	}

	Assert(buffer->length <= buffer->capacity);
	if(buffer->length >= buffer->capacity) {
		buffer->capacity *= 1.5;
		buffer->items = realloc(buffer->items, buffer->capacity);
	}

	MemoryMove(buffer->items + caret + 1, buffer->items + caret, (buffer->length - caret) * sizeof(*buffer->items));
	buffer->items[caret] = codepoint;
	buffer->length += 1;
}

Vector2 caret_position(Font font, i32 font_size, u64 caret, i32*codepoints, u64 codepoints_length, f32 line_gap) {
	f32 scale = font_size / (f32)font.baseSize;
	f32 x = 0, y = 0;

	// TODO: does this make sense?
	if(caret >= codepoints_length) {
		caret = codepoints_length - 1;
	}

	for(u64 i = 0; i < caret; i++) {
		if(codepoints[i] == '\n') {
			x = 0;
			y += font_size + line_gap;
			continue;
		} 

		i32 glyph_index = GetGlyphIndex(font, codepoints[i]);
		if(font.glyphs[glyph_index].advanceX > 0) {
			x += font.glyphs[glyph_index].advanceX * scale;
		} else {
			// NOTE: this feels hacky. it's a workaround in case we can't get the advanceX for a glyph. Raylib does the same thing, so im doing it to keep it consistent.
			x += font.recs[glyph_index].width * scale;
		}
	}

	return (Vector2){.x = x, .y = y};
}
