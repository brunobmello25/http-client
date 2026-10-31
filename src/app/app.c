#include <stdio.h>
#include "app.h"
#include "raylib.h"

#include "ui/ui.h"

static AppState* s;

extern APP_SET_STATE(app_set_state) {
	s = state;
}

extern APP_INIT(app_init) {
	AppState* state = PushStruct(permanent_arena, AppState);
	state->permanent_arena = permanent_arena;
	state->frame_arena = frame_arena;

	s = state;

	return state;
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
	DrawTextPro(GetFontDefault(),
				"hello world",
				(Vector2){.x = x + padding, .y = y + padding},
				(Vector2){0, 0}, 0, 32, 0, WHITE);
	EndDrawing();

	if(IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE)) {
		printf("backspace\n");
	}

	ArenaClear(s->frame_arena);
}

#include "ui/ui.c"
