#ifndef TEXT_INPUT_H
#define TEXT_INPUT_H

#include <raylib.h>

#include "./base/base_core.h"

typedef struct {
	i32 *items; // utf-8 codepoints
	u64 length;
	u64 capacity;
} TextBuffer;

typedef struct {
	TextBuffer buffer;
} TextInput;

TextInput text_input_init();

void text_input_insert_codepoint_at_caret(TextInput *text_input, i32 codepoint, u64 caret);

Vector2 caret_position(Font font, i32 font_size, u64 caret, i32*codepoints, u64 codepoints_length, f32 line_gap);

#endif
