#include "ui/ui.h"
#include "base/base_arena.h"
#include "base/base_core.h"
#include "base/base_string.h"

#include <raylib.h>
#include <math.h>
#include <string.h>

static UI* s_ui;

#ifdef ENABLE_HACKY
static Color bg_color = { 30, 30, 30, 255 };
static Color text_color = { 255, 255, 255, 255 };
#endif

static Rectangle rect_intersect(Rectangle a, Rectangle b) {
	f32 x1 = Max(a.x, b.x);
	f32 y1 = Max(a.y, b.y);
	f32 x2 = Min(a.x + a.width, b.x + b.width);
	f32 y2 = Min(a.y + a.height, b.y + b.height);

	if(x2 < x1 || y2 < y1) {
		return (Rectangle){0};
	}

	return (Rectangle){.x = x1, .y = y1, .width = x2 - x1, .height = y2 - y1};
}

static Rectangle rect_inset(Rectangle a, f32 amount) {
	Rectangle result = a;
	result.x += amount;
	result.y += amount;
	result.width -= 2*amount;
	result.height -= 2*amount;
	return result;
}

static void measure_absolute_values(UI_Box* node) {
	UI_Axis2 primary_axis = node->child_axis;

	i32 child_count = 0;
	f32 max_child_size[UI_Axis2_COUNT] = {0};
	f32 total_child_size[UI_Axis2_COUNT] = {0};

	UI_Box* child = node->first;
	while(child) {
		Assert(strcmp(node->id, child->parent->id) == 0);

		child_count += 1;
		measure_absolute_values(child);

		max_child_size[UI_Axis2_X] = Max(max_child_size[UI_Axis2_X], child->intrinsic[UI_Axis2_X]);
		max_child_size[UI_Axis2_Y] = Max(max_child_size[UI_Axis2_Y], child->intrinsic[UI_Axis2_Y]);

		total_child_size[UI_Axis2_X] += child->intrinsic[UI_Axis2_X];
		total_child_size[UI_Axis2_Y] += child->intrinsic[UI_Axis2_Y];

		child = child->next;
	}

	for(UI_Axis2 axis = 0; axis < UI_Axis2_COUNT; axis++) {
		switch(node->size[axis].kind) {
		default: break;
		case UI_SizeKind_Pixels: {
			node->intrinsic[axis] = node->size[axis].magnitude;
		} break;
		case UI_SizeKind_Text: {
			if(node->text) {
				// TODO: support stack styles with multiple fonts and font sizes
				Vector2 measure = MeasureTextEx(GetFontDefault(), node->text, 24, 0);

				Assert(UI_Axis2_COUNT == 2);
				if(axis == UI_Axis2_X) {
					node->intrinsic[axis] = measure.x;
				} else if(axis == UI_Axis2_Y) {
					node->intrinsic[axis] = measure.y;
				}
			}

			// NOTE: padding for start and end
			node->intrinsic[axis] += 2 * node->padding + 2 * node->border_thickness;
		} break;
		case UI_SizeKind_Fit: {
			if(axis == primary_axis) {
				node->intrinsic[axis] = total_child_size[axis];
			} else {
				node->intrinsic[axis] = max_child_size[axis];
			}

			// NOTE: padding for start and end
			node->intrinsic[axis] += 2 * node->padding + 2 * node->border_thickness;

			// NOTE: gap only on the child main axis
			if(axis == primary_axis && child_count > 0) {
				Assert(child_count > 0);
				node->intrinsic[axis] += (child_count - 1) * node->child_gap; // fencepost
			}
		} break;
		}
	}
}

static void measure_dependent_values(UI_Box* node) {
	Assert(UI_Axis2_COUNT == 2);

	Rectangle padding_box = rect_inset(node->computed_rect, node->border_thickness);
	/* node->inner_rect = (Rectangle){ .x      = node->computed_rect.x      +   node->padding, */
	/* 								.y      = node->computed_rect.y      +   node->padding, */
	/* 								.width  = node->computed_rect.width  - 2*node->padding, */
	/* 								.height = node->computed_rect.height - 2*node->padding}; */
	node->inner_rect = rect_inset(padding_box, node->padding);
	f32 inner_pos[UI_Axis2_COUNT] = {0};
	f32 inner_size[UI_Axis2_COUNT] = {0};
	inner_pos[UI_Axis2_X] = node->inner_rect.x;
	inner_pos[UI_Axis2_Y] = node->inner_rect.y;
	inner_size[UI_Axis2_X] = node->inner_rect.width;
	inner_size[UI_Axis2_Y] = node->inner_rect.height;

	UI_Axis2 main_axis = node->child_axis;
	UI_Axis2 cross_axis = (main_axis == UI_Axis2_X) ? UI_Axis2_Y : UI_Axis2_X;

	i32 child_count = 0;
	f32 fixed_main = 0;
	f32 percent_main = 0;
	f32 total_weight_main = 0;

	for(UI_Box* child = node->first; child; child = child->next) {
		child_count += 1;

		switch(child->size[main_axis].kind) {
			case UI_SizeKind_Pixels:
			case UI_SizeKind_Text:
			case UI_SizeKind_Fit: {
				fixed_main += child->intrinsic[main_axis];
			} break;
			case UI_SizeKind_Percent: {
				percent_main += child->size[main_axis].magnitude * inner_size[main_axis];
			} break;
			case UI_SizeKind_Grow: {
				total_weight_main += child->size[main_axis].magnitude;
			} break;
		}
	}

	f32 child_gap_total = (child_count > 0) ? ((child_count - 1) * node->child_gap) : 0;
	f32 leftover_main = inner_size[main_axis] - fixed_main - percent_main - child_gap_total;
	leftover_main = Max(leftover_main, 0);

	f32 cursor_start = inner_pos[main_axis];

	Rectangle children_clip_rect = (node->flags & UI_BoxFlag_Clip)
		? rect_intersect(node->clip_rect, padding_box) : node->clip_rect;

	for(UI_Box* child = node->first; child; child = child->next) {
		f32 child_size_main = 0;
		f32 child_size_cross = 0;
		f32 child_slack = 0;
		switch(child->size[main_axis].kind) {
			case UI_SizeKind_Fit:
			case UI_SizeKind_Text:
			case UI_SizeKind_Pixels: {
				child_size_main = child->intrinsic[main_axis];
			} break;
			case UI_SizeKind_Percent: {
				child_size_main = child->size[main_axis].magnitude * inner_size[main_axis];
			} break;
			case UI_SizeKind_Grow: {
				child_size_main = (total_weight_main > 0) ? ((child->size[main_axis].magnitude / total_weight_main) * leftover_main) : 0;
			} break;
		}

		switch(child->size[cross_axis].kind) {
			case UI_SizeKind_Fit:
			case UI_SizeKind_Text:
			case UI_SizeKind_Pixels: {
				child_size_cross = child->intrinsic[cross_axis];
			} break;
			case UI_SizeKind_Percent: {
				child_size_cross = child->size[cross_axis].magnitude * inner_size[cross_axis];
			} break;
			case UI_SizeKind_Grow: {
				child_size_cross = child->size[cross_axis].magnitude * inner_size[cross_axis];
			} break;
		}

		child_slack = inner_size[cross_axis] - child_size_cross;

		f32 align_offset = 0;
		switch(node->align) {
		default: break;
		case UI_Align_Center:  align_offset    += child_slack / 2; break;
		case UI_Align_End:     align_offset    += child_slack; break;
		case UI_Align_Stretch: child_size_cross = inner_size[cross_axis];
		}
		if(main_axis == UI_Axis2_X) {
			child->computed_rect.x = cursor_start;
			child->computed_rect.y = inner_pos[cross_axis] + align_offset;
			child->computed_rect.width = child_size_main;
			child->computed_rect.height = child_size_cross;
		} else {
			child->computed_rect.x = inner_pos[cross_axis] + align_offset;
			child->computed_rect.y = cursor_start;
			child->computed_rect.width = child_size_cross;
			child->computed_rect.height = child_size_main;
		}
		cursor_start += child_size_main + node->child_gap;

		child->clip_rect = children_clip_rect;

		measure_dependent_values(child);
	}
}

UI* UI_Init(Arena* permanent_arena) {
	UI* ui = PushStruct(permanent_arena, UI);
	ui->permanent_arena = permanent_arena;

	for(i32 i = 0; i < ArrayCount(ui->build_arenas); i++) {
		ui->build_arenas[i] = ArenaAlloc(KB(512));
	}

	return ui;
}

void UI_BeginFrame(UI* ui) {
	s_ui = ui;

	s_ui->window_width = GetScreenWidth();
	s_ui->window_height = GetScreenHeight();

	s_ui->arena = s_ui->build_arenas[s_ui->frame_index % ArrayCount(s_ui->build_arenas)];
	ArenaClear(s_ui->arena);

	UI_Box* root = PushStruct(s_ui->arena, UI_Box);

	root->id = "ROOT_ELEMENT_ID";
	root->size[UI_Axis2_X] = UI_Px(s_ui->window_width);
	root->size[UI_Axis2_Y] = UI_Px(s_ui->window_height);

	root->flags = UI_BoxFlag_DrawBackground;

	root->computed_rect = (Rectangle){.x = 0, .y = 0, .width = s_ui->window_width, .height = s_ui->window_height};
	root->clip_rect = root->computed_rect;
	root->child_axis = UI_Axis2_Y;

	s_ui->root = root;
	UI_PushParent(root);
}

static void scissor_box_begin(UI_Box* box) {
	BeginScissorMode((i32)roundf(box->clip_rect.x),
					 (i32)roundf(box->clip_rect.y),
					 (i32)roundf(box->clip_rect.width),
					 (i32)roundf(box->clip_rect.height));
}

static void scissor_box_end() {
	EndScissorMode();
}

static void render_box(UI_Box* node) {
	scissor_box_begin(node);

	if(node->flags & UI_BoxFlag_DrawBackground) {
		DrawRectangleRec(node->computed_rect, bg_color);
	}
	if(node->flags & UI_BoxFlag_DrawBorder) {
		DrawRectangleLinesEx(node->computed_rect, node->border_thickness, node->border_color);
	}
	for(UI_Box* child = node->first; child; child = child->next) {
		render_box(child);
		scissor_box_begin(node);
	}
	if(node->flags & UI_BoxFlag_DrawText && node->text) {
		// TODO: should i consider padding in this position?
		Vector2 pos = {node->inner_rect.x, node->inner_rect.y};
		DrawTextEx(GetFontDefault(), node->text, pos, 24, 0, text_color);
	}

	scissor_box_end();
}

void UI_EndFrame() {
	UI_Box* root = s_ui->root;

	measure_absolute_values(root);
	measure_dependent_values(root);

	render_box(root);

	UI_PopParent();
	Assert(!s_ui->parent_stack);

	s_ui->frame_index += 1;
}

void UI_PushParent(UI_Box* parent) {
	UI_BoxStackNode* node = PushStruct(s_ui->arena, UI_BoxStackNode);
	node->e = parent;
	node->next = s_ui->parent_stack;
	s_ui->parent_stack = node;
}

void UI_PopParent() {
	Assert(s_ui->parent_stack);
	s_ui->parent_stack = s_ui->parent_stack->next;
}

UI_Box* UI_BoxMake_(const char* id, UI_BoxMakeParams params) {
	UI_Box* box = PushStruct(s_ui->arena, UI_Box);

	box->id = id;
	box->state = UI_BoxStateGet(box->id);
	box->flags = params.flags;
	box->size[UI_Axis2_X] = params.size[UI_Axis2_X];
	box->size[UI_Axis2_Y] = params.size[UI_Axis2_Y];
	// TODO: maybe gate this text calculation only if flag and text were actually provided
	box->text = string_to_cstr(s_ui->arena, params.text);
	box->padding = params.padding;
	box->align = params.align;
	box->child_gap = params.child_gap;
	box->child_axis = params.child_axis;
	box->border_color = params.border_color;
	box->border_thickness = params.border_thickness;

	Assert(s_ui->parent_stack); // there should always be a valid parent on the stack
	box->parent = s_ui->parent_stack->e;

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

static u64 hash_ui_box_id(const char*id) {
	u64 hash = 14695981039346656037ull; // FNV-1a 64 offset basis
	for (const u8* p = (const u8*)id; *p; p++) {
		hash ^= *p;
		hash *= 1099511628211ull; // FNV-1a 64 prime
	}
	return hash;
}

UI_BoxState* UI_BoxStateGet(const char* id) {
	u64 id_hash = hash_ui_box_id(id);
	u64 index = id_hash % ArrayCount(s_ui->box_state_hash_table);

	for(UI_BoxState* state = s_ui->box_state_hash_table[index]; state; state = state->next_in_hash_table) {
		if(state->id_hash == id_hash) {
			Assert(state->last_frame_index != s_ui->frame_index);
			state->last_frame_index = s_ui->frame_index;
			return state;
		}
	}

	UI_BoxState* created = PushStruct(s_ui->permanent_arena, UI_BoxState);
	created->id_hash = id_hash;
	created->last_frame_index = s_ui->frame_index;
	created->next_in_hash_table = s_ui->box_state_hash_table[index];
	s_ui->box_state_hash_table[index] = created;

	return created;
}
