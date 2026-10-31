#include "app.h"
#include "base/base_arena.h"
#include "base/base_string.h"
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

	state->ui = UI_Init(state->permanent_arena);

	s = state;
	return state;
}

extern APP_LOOP(app_loop) {
	BeginDrawing();
	ClearBackground(PURPLE);
	UI_BeginFrame(s->ui);

	UI_BoxMake( .flags = UI_BoxFlag_DrawBackground | UI_BoxFlag_DrawBorder | UI_BoxFlag_DrawText,
				.text = string_from_lit("Hello, UI!"),
				.size  = {UI_Grow(1), UI_Pix(48)});

	UI_EndFrame();
	EndDrawing();

	ArenaClear(s->frame_arena);
}

#include "ui/ui.c"
