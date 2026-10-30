#include <raylib.h>
#include <strings.h>

#include "base/base_arena.h"
#include "base/base_core.h"
#include "base/base_string.h"
#include "text_input.h"

static Font quicksans_semibold;

#define LINE_GAP 2.0f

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
		Vector2 caret_pos = caret_position(quicksans_semibold, font_size, caret, input.buffer.items, input.buffer.length, LINE_GAP);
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
#include "text_input.c"
