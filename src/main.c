#include <raylib.h>

#include "base/base_arena.h"
#include "base/base_string.h"

static Font quicksans_semibold;

int main(void) {
	InitWindow(900, 600, "HTTP Client");

	Arena *permanent_arena = ArenaAlloc(GB(64), KB(512));
	Arena *frame_arena = ArenaAlloc(GB(64), KB(512));

	String input_content =
		string_from_cstr(permanent_arena, "Hello Text Input");

	// TODO: bundle this into the compiled binary
	quicksans_semibold = LoadFont("./resources/Quicksand-Semibold.ttf");

	while (!WindowShouldClose()) {
		BeginDrawing();
		ClearBackground(PURPLE);

		i32 width = 200;
		i32 height = 200;
		i32 x = GetScreenWidth() / 2 - width / 2;
		i32 y = GetScreenHeight() / 2 - height / 2;
		i32 padding = 4;

		DrawRectangle(x, y, width, height, GetColor(0x111111ff));
		DrawTextPro(quicksans_semibold,
					string_to_cstr(frame_arena, input_content),
					(Vector2){.x = x + padding, .y = y + padding},
					(Vector2){0, 0}, 0, 16, 0, WHITE);

		EndDrawing();

		ArenaClear(frame_arena);
	}

	return 0;
}

#include "base/base_arena.c"
#include "base/base_string.c"
#include "os/os_core_linux.c"
