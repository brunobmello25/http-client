#include <stdio.h>
#include "app.h"
#include "raylib.h"

static AppState* s;

extern APP_SET_STATE(app_set_state) {
	s = state;
}

extern APP_INIT(app_init) {
	AppState* state = PushStruct(permanent_arena, AppState);
	state->permanent_arena = permanent_arena;
	state->frame_arena = frame_arena;

	// TODO: bundle this into the compiled binary
	state->quicksans_semibold = LoadFont("./resources/Quicksand-Semibold.ttf");

	state->input_content = string_from_cstr(state->permanent_arena, "Hello Text Input");

	s = state;

	return state;
}

extern APP_SHOULD_LOOP(app_should_loop) {
	return !WindowShouldClose();
}

extern APP_LOOP(app_loop) {
	BeginDrawing();
	ClearBackground(PURPLE);

	i32 width = 200;
	i32 height = 200;
	i32 x = GetScreenWidth() / 2 - width / 2;
	i32 y = GetScreenHeight() / 2 - height / 2;
	i32 padding = 4;

	DrawRectangle(x, y, width, height, GetColor(0x111111ff));
	DrawTextPro(s->quicksans_semibold,
				string_to_cstr(s->frame_arena, s->input_content),
				(Vector2){.x = x + padding, .y = y + padding},
				(Vector2){0, 0}, 0, 16, 0, WHITE);
	EndDrawing();

	if(IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE)) {
		printf("backspace\n");
	}

	ArenaClear(s->frame_arena);
}
