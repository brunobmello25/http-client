#include <raylib.h>
#include <stdlib.h>
#include <strings.h>

#include "base/base_arena.h"
#include "base/base_arr.h"
#include "base/base_core.h"
#include "base/base_string.h"

static Font quicksans_semibold;

#define LINE_GAP 2.0f

typedef struct {
	i32 *items; // utf-8 codepoints
	u64 length;
	u64 capacity;
} TextBuffer;

typedef struct {
	TextBuffer buffer;
} TextInput;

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

Vector2 caret_position(Font font, i32 font_size, u64 caret, i32*codepoints, u64 codepoints_length) {
	f32 scale = font_size / (f32)font.baseSize;
	f32 x = 0, y = 0;

	// TODO: does this make sense?
	if(caret >= codepoints_length) {
		caret = codepoints_length - 1;
	}

	for(u64 i = 0; i < caret; i++) {
		if(codepoints[i] == '\n') {
			x = 0;
			y += font_size + LINE_GAP;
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

int main(void) {
	InitWindow(900, 600, "HTTP Client");
	SetTextLineSpacing(LINE_GAP);

	Arena *frame_arena = ArenaAlloc(KB(512));

	// TODO: bundle this into the compiled binary
	quicksans_semibold = LoadFont("./resources/Quicksand-Semibold.ttf");

	i32 input_width = 200;
	i32 input_height = 200;
	i32 input_x = GetScreenWidth() / 2 - input_width / 2;
	i32 input_y = GetScreenHeight() / 2 - input_height / 2;
	i32 input_padding = 4;
	Vector2 input_position = {input_x + input_padding, input_y + input_padding};
	i32 font_size = 16;
	i32 caret = 0;
	f32 line_height = quicksans_semibold.baseSize * (font_size / (f32)quicksans_semibold.baseSize) + LINE_GAP;

	TextInput input = text_input_init();
	text_input_insert_codepoint_at_caret(&input, 'a', 0);
	text_input_insert_codepoint_at_caret(&input, 'n', 0);
	text_input_insert_codepoint_at_caret(&input, 'a', 0);
	text_input_insert_codepoint_at_caret(&input, 'n', 0);
	text_input_insert_codepoint_at_caret(&input, 'a', 0);
	text_input_insert_codepoint_at_caret(&input, 'b', 0);

	while (!WindowShouldClose()) {
		if(IsKeyPressed(KEY_LEFT)) {
			caret -= 1;
		} 
		if(IsKeyPressed(KEY_RIGHT)) {
			caret += 1;
		}

		BeginDrawing();
		ClearBackground(PURPLE);

		DrawRectangle(input_x, input_y, input_width, input_height, GetColor(0x111111ff));
		DrawTextPro(quicksans_semibold,
					cstr_from_codepoints(frame_arena, input.buffer.items, input.buffer.length),
					input_position,
					(Vector2){0, 0}, 0, font_size, 0, WHITE);
		Vector2 caret_pos = caret_position(quicksans_semibold, font_size, caret, input.buffer.items, input.buffer.length);
		caret_pos.x += input_position.x;
		caret_pos.y += input_position.y;
		DrawRectangle(caret_pos.x, caret_pos.y, 1, line_height, RED);

		EndDrawing();

		ArenaClear(frame_arena);
	}

	return 0;
}

#include "base/base_arena.c"
#include "base/base_string.c"
