#include "ui/ui.h"
#include "base/base_arena.h"
#include "base/base_core.h"
#include "base/base_string.h"
#include <raylib.h>

static UI* s_ui;

static void measure_absolute_values(UI_Box* node) {
	UI_Box* child = node->first;

	i32 child_count = 0;
	f32 max_child_axis_size = 0;

	while(child) {
		child_count += 1;
		measure_absolute_values(child);

		if(child->intrinsic[node->child_axis] > max_child_axis_size) {
			max_child_axis_size = child->intrinsic[node->child_axis];
		}

		child = child->next;
	}

	for(UI_Axis2 axis = 0; axis < UI_Axis2_COUNT; axis++) {
		switch(node->size[axis].kind) {
		case UI_SizeKind_Pixels: {
			node->intrinsic[axis] = node->size[axis].magnitude;
		} break;
		case UI_SizeKind_Text: {
			if(node->text) {
				// TODO: support stack styles with multiple fonts and font sizes
				Vector2 measure = MeasureTextEx(GetFontDefault(), node->text, 24, 0);

				if(axis == UI_Axis2_X) {
					node->intrinsic[axis] = measure.x;
				} else if(axis == UI_Axis2_Y) {
					node->intrinsic[axis] = measure.y;
				}
			}
		} break;
		case UI_SizeKind_Fit: {
			UI_Box* child = node->first;

			while(child) {
				if(node->child_axis == axis) {
					node->intrinsic[axis] += child->intrinsic[axis];
				} else {
					node->intrinsic[axis] = max_child_axis_size;
				}

				child = child->next;
			}

			// TODO: gap
			node->intrinsic[axis] += 2 * node->padding;

			if(node->child_axis == axis) {
				node->intrinsic[axis] += (child_count - 1) * node->gap; // fencepost
			}
		} break;
		}
	}
}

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

	root->computed_rect = (Rectangle){.x = 0, .y = 0, .width = s_ui->window_width, .height = s_ui->window_height};
	root->clip_rect = root->computed_rect;
	root->child_axis = UI_Axis2_Y;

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

	box->parent = s_ui->current_parent;

	UI_Box* child = box->parent->first;
	if(child) {
		while(child->next) {
			child = child->next;
		}
		child->next = box;
	} else {
		box->parent->first = box;
	}

	return box;
}
