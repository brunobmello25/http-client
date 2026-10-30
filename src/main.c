#include <raylib.h>

#include "base/base_arena.h"
#include "base/base_arr.h"
#include "base/base_string.h"

static Font quicksans_semibold;

typedef struct {
	u8 *items;
	u64 length;
	u64 capacity;
} TextBuffer;

typedef struct {
	u64 start;
	u64 end;
} Line;

typedef struct {
	Line* items;
	u64 length;
	u64 capacity;
} Lines;

typedef struct {
	TextBuffer buffer;
	Lines lines;
} TextInput;

TextInput text_input_init() {
	Lines lines = {0};
	arr_init(&lines, 1000);

	TextBuffer buffer = {0};
	arr_init(&buffer, 1024 * lines.capacity);

	TextInput result = {0};
	result.buffer = buffer;
	result.lines = lines;
	return result;
}

int main(void) {
	InitWindow(900, 600, "HTTP Client");

	Arena *frame_arena = ArenaAlloc(KB(512));

	// TODO: bundle this into the compiled binary
	quicksans_semibold = LoadFont("./resources/Quicksand-Semibold.ttf");

	i32 input_width = 200;
	i32 input_height = 200;
	i32 input_x = GetScreenWidth() / 2 - input_width / 2;
	i32 input_y = GetScreenHeight() / 2 - input_height / 2;
	i32 input_padding = 4;

	TextInput input = text_input_init();

	while (!WindowShouldClose()) {
		BeginDrawing();
		ClearBackground(PURPLE);

		DrawRectangle(input_x, input_y, input_width, input_height, GetColor(0x111111ff));
		DrawTextPro(quicksans_semibold,
					string_to_cstr(frame_arena, input_content),
					(Vector2){.x = input_x + input_padding, .y = input_y + input_padding},
					(Vector2){0, 0}, 0, 16, 0, WHITE);

		EndDrawing();

		ArenaClear(frame_arena);
	}

	return 0;
}

#include "base/base_arena.c"
#include "base/base_string.c"
