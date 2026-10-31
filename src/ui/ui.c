#include "ui/ui.h"
#include "base/base_arena.h"
#include "base/base_core.h"
#include "base/base_string.h"
#include <raylib.h>

static UI* s_ui;

UI* UI_Init(Arena* arena) {
	UI* ui = PushStruct(arena, UI);

	for(i32 i = 0; i < ArrayCount(ui->build_arenas); i++) {
		ui->build_arenas[i] = ArenaAlloc(MB(8));
	}

	return ui;
}

void UI_BeginFrame(UI* ui) {
	s_ui = ui;

	s_ui->window_width = GetScreenWidth();
	s_ui->window_height = GetScreenHeight();

	s_ui->arena = s_ui->build_arenas[s_ui->run_index % ArrayCount(s_ui->build_arenas)];

	UI_Box* root = PushStruct(s_ui->arena, UI_Box);

	root->size[UI_Axis2_X] = UI_Pix(s_ui->window_width);
	root->size[UI_Axis2_Y] = UI_Pix(s_ui->window_height);

	root->flags = UI_BoxFlag_DrawBackground | UI_BoxFlag_DrawText | UI_BoxFlag_DrawBorder;

	s_ui->current_parent = root;
}

void UI_EndFrame() {
	ArenaClear(s_ui->arena);
	s_ui->run_index += 1;
}

UI_Box* UI_BoxMake_(UI_BoxMakeParams params) {
	UI_Box* box = PushStruct(s_ui->arena, UI_Box);

	box->flags = params.flags;
	box->size[UI_Axis2_X] = params.size[UI_Axis2_X];
	box->size[UI_Axis2_Y] = params.size[UI_Axis2_Y];
	box->text = string_to_cstr(s_ui->arena, params.text);

	return box;
}
