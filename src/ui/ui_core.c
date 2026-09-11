#include "ui_core.h"
#include "generated/ui.meta.h"

global UI_Box ui_g_nil_box = {
	.first = &ui_g_nil_box,
	.last = &ui_g_nil_box,
	.next = &ui_g_nil_box,
	.prev = &ui_g_nil_box,
	.parent = &ui_g_nil_box,
	.child_count = 0,
	.key = {0},
	.flags = 0,
	.pref_size = {0},
	.child_layout_axis = Axis2_X,
	.hover_cursor = OS_CursorKind_Null,
	.opacity = 1.f,
	.calc_size = {0},
	.calc_rel_pos = {0},
	.rect = {0},
	.hot_t = 0,
	.active_t = 0,
	.disabled_t = 0,
	.background_color = {{0}},
	.border_color = {{0}},
	.corner_radii = {0, 0, 0, 0},
	.border_thickness = 0,
};

per_thread UI_State *ui_state = 0;

root_function UI_Key UI_KeyZero(void) {
	UI_Key result = {0};
	return result;
}

root_function b32 UI_KeyMatch(UI_Key a, UI_Key b) {
	return a.u64[0] == b.u64[0];
}

root_function UI_Key UI_KeyFromString(String8 string) {
	UI_Key key = {0};
	if (string.size != 0) {
		u64 hash = 5381; // djb2 hash
		for (u64 i = 0; i < string.size; i += 1) {
			hash = ((hash << 5) + hash) + string.str[i];
		}
		key.u64[0] = hash;
	}
	return key;
}

root_function Arena *UI_BuildArena(void) {
	return ui_state->build_arenas[ui_state->build_gen % 2];
}

root_function Arena *UI_PushArena(void) {
	return ui_state->frame_arenas[ui_state->build_gen % 2];
}

root_function void UI_BeginFrame(Vec2I64 root_dim) {
	local_persist b32 initialized = 0;
	if (!initialized) {
		UI_State *state = UI_StateAlloc();
		UI_SelectState(state);
		initialized = 1;
	}
	ui_state->build_gen += 1;
}

root_function void UI_EndFrame(void) {
	// TODO: arena clear, reset state
}

root_function void UI_BeginBuild(Arena *arena, Vec2I64 root_dim) {
	ArenaClear(UI_BuildArena());

	ui_state->root = &ui_g_nil_box;
	UI_InitStacks(ui_state);

	// root box sized to window
	UI_PushPrefWidth(UI_Pixels((f32)root_dim.x, 1.0f));
	UI_PushPrefHeight(UI_Pixels((f32)root_dim.y, 1.0f));
	UI_PushChildLayoutAxis(Axis2_Y);

	UI_Box *root = UI_BoxMake(UI_KeyZero(), 0);
	root->rect = R2F32(V2F32(0, 0), V2F32(root_dim.x, root_dim.y));
	UI_PushParent(root);

	// default style stacks
	UI_PushBackgroundColor(V4(0.1f, 0.13f, 0.14f, 0.7f));
	UI_PushBorderColor(V4(1, 1, 1, 0.3f));
	UI_PushBorderThickness(1.0f);
	UI_PushCornerRadius(0.0f);
}

root_function void UI_EndBuild(void) {
	UI_PopParent();
	for (Axis2 axis = (Axis2)0; axis < Axis2_COUNT; axis = (Axis2)(axis + 1)) {
		UI_LayoutRoot(UI_Root(), axis);
	}
}

root_function UI_Box *UI_BoxMake(UI_Key key, UI_BoxFlags flags) {
	UI_Box *box = PushStruct(UI_BuildArena(), UI_Box);

	box->first = box->last = box->next = box->prev = &ui_g_nil_box;
	box->child_count = 0;

	box->key = key;

	// preferences from stacks
	box->flags = flags | UI_TopFlags();
	box->pref_size[Axis2_X] = UI_TopPrefWidth();
	box->pref_size[Axis2_Y] = UI_TopPrefHeight();
	box->child_layout_axis = UI_TopChildLayoutAxis();
	box->hover_cursor = UI_TopHoverCursor();
	box->opacity = UI_TopOpacity();
	box->background_color = UI_TopBackgroundColor();
	box->border_color = UI_TopBorderColor();
	box->corner_radii[Corner_00] = UI_TopCornerRadius00();
	box->corner_radii[Corner_01] = UI_TopCornerRadius01();
	box->corner_radii[Corner_10] = UI_TopCornerRadius10();
	box->corner_radii[Corner_11] = UI_TopCornerRadius11();
	box->border_thickness = UI_TopBorderThickness();

	UI_Box *parent = UI_TopParent();
	if (!UI_BoxIsNil(parent)) {
		if (UI_BoxIsNil(parent->first)) {
			parent->first = box;
			parent->last = box;
		} else {
			box->parent = parent;
			parent->last->next = box;
			box->prev = parent->last;
			parent->last = box;
		}
		parent->child_count += 1;
	}

	if (UI_BoxIsNil(parent)) {
		ui_state->root = box;
	}

	return box;
}

root_function b32 UI_BoxIsNil(UI_Box *box) {
	return box == 0 || box == &ui_g_nil_box;
}

root_function UI_Box *UI_Root(void) { return ui_state->root; }

root_function UI_BoxRec UI_BoxRecurseDepthFirst(UI_Box *box, UI_Box *stopper,
												MemberOffset sib,
												MemberOffset child) {
	UI_BoxRec rec = {0};
	rec.next = &ui_g_nil_box;
	if (!UI_BoxIsNil(MemberFromOff(box, UI_Box *, child))) {
		rec.next = MemberFromOff(box, UI_Box *, child);
		rec.push_count = 1;
	} else {
		for (UI_Box *b = box; !UI_BoxIsNil(b) && b != stopper; b = b->parent) {
			if (!UI_BoxIsNil(MemberFromOff(b, UI_Box *, sib))) {
				rec.next = MemberFromOff(b, UI_Box *, sib);
				break;
			}
			rec.pop_count += 1;
		}
	}
	return rec;
}

root_function void UI_BoxEquipStyle(UI_Box *box, Vec4F32 bg_color,
									Vec4F32 border_color, f32 corner_radius,
									f32 border_thickness) {
	box->background_color = bg_color;
	box->border_color = border_color;
	box->border_thickness = border_thickness;
	for (Corner c = Corner_00; c < Corner_COUNT; c++) {
		box->corner_radii[c] = corner_radius;
	}
}

root_function UI_Signal UI_SignalFromBox(UI_Box *box) {
	// TODO: interaction handling
	UI_Signal signal = {0};
	return signal;
}

root_function void UI_PushCornerRadius(f32 v) {
	UI_PushCornerRadius00(v);
	UI_PushCornerRadius01(v);
	UI_PushCornerRadius10(v);
	UI_PushCornerRadius11(v);
}

root_function void UI_PopCornerRadius(void) {
	UI_PopCornerRadius00();
	UI_PopCornerRadius01();
	UI_PopCornerRadius10();
	UI_PopCornerRadius11();
}

root_function void UI_PushPrefSize(Axis2 axis, UI_Size v) {
	switch (axis) {
	case Axis2_X:
		UI_PushPrefWidth(v);
		break;
	case Axis2_Y:
		UI_PushPrefHeight(v);
		break;
	default:
		break;
	}
}

root_function void UI_PopPrefSize(Axis2 axis) {
	switch (axis) {
	case Axis2_X:
		UI_PopPrefWidth();
		break;
	case Axis2_Y:
		UI_PopPrefHeight();
		break;
	default:
		break;
	}
}

root_function void UI_LayoutRoot(UI_Box *root, Axis2 axis) {
	// pass 1: independent sizes (pixels only)
	for (UI_Box *box = root->first; !UI_BoxIsNil(box); box = box->next) {
		if (box->pref_size[axis].kind == UI_SizeKind_Pixels) {
			box->calc_size.v[axis] = box->pref_size[axis].value;
		}
	}

	// pass 2: downward-dependent sizes (post-order: children first)
	for (UI_Box *child = root->first; !UI_BoxIsNil(child);
		 child = child->next) {
		UI_LayoutRoot(child, axis);
	}
	if (root->pref_size[axis].kind == UI_SizeKind_ChildrenSum) {
		f32 value = 0;
		for (UI_Box *child = root->first; !UI_BoxIsNil(child);
			 child = child->next) {
			if (root->child_layout_axis == axis) {
				// soma o tamanho dos filhos no eixo principal
				value += child->calc_size.v[axis];
			} else {
				// usa o tamanho do maior filho no eixo secundário
				value = Max(value, child->calc_size.v[axis]);
			}
		}
		root->calc_size.v[axis] = value;
	} else if (root->pref_size[axis].kind == UI_SizeKind_LargestChild) {
		f32 value = 0;
		for (UI_Box *child = root->first; !UI_BoxIsNil(child);
			 child = child->next) {
			value = Max(value, child->calc_size.v[axis]);
		}
		root->calc_size.v[axis] = value;
	}

	// pass 3: position children + write rect
	if (root->child_layout_axis == axis) {
		f32 p = 0;
		for (UI_Box *child = root->first; !UI_BoxIsNil(child);
			 child = child->next) {
			child->calc_rel_pos.v[axis] = p;
			p += child->calc_size.v[axis];
		}
	} else {
		for (UI_Box *child = root->first; !UI_BoxIsNil(child);
			 child = child->next) {
			child->calc_rel_pos.v[axis] = 0;
		}
	}

	// pass 4: write rect for children
	for (UI_Box *child = root->first; !UI_BoxIsNil(child);
		 child = child->next) {
		child->rect.p0.v[axis] =
			root->rect.p0.v[axis] + child->calc_rel_pos.v[axis];
		child->rect.p1.v[axis] =
			child->rect.p0.v[axis] + child->calc_size.v[axis];
	}
}

root_function UI_State *UI_StateAlloc(void) {
	Arena *arena = ArenaAlloc(GB(64), MB(1));
	UI_State *state = PushStruct(arena, UI_State);
	state->arena = arena;

	state->frame_arenas[0] = ArenaAlloc(GB(64), MB(1));
	state->frame_arenas[1] = ArenaAlloc(GB(64), MB(1));
	state->build_arenas[0] = ArenaAlloc(GB(64), MB(1));
	state->build_arenas[1] = ArenaAlloc(GB(64), MB(1));

	UI_InitStackNils(state);
	state->build_gen = 0;
	return state;
}

root_function UI_State *UI_SelectedState(void) { return ui_state; }

root_function void UI_SelectState(UI_State *state) { ui_state = state; }

root_function void UI_StateRelease(UI_State *state) {
	ArenaRelease(state->frame_arenas[0]);
	ArenaRelease(state->frame_arenas[1]);
	ArenaRelease(state->build_arenas[0]);
	ArenaRelease(state->build_arenas[1]);

	ArenaRelease(state->arena);
}

//- stack implementation macros

#define UI_StackTopImpl(state, name_upper, name_lower)                         \
	return state->name_lower##_stack.top->v;

#define UI_StackPushImpl(state, name_upper, name_lower, type, new_value)       \
	UI_##name_upper##Node *node = state->name_lower##_stack.free;              \
	if (node != 0) {                                                           \
		StackPop(state->name_lower##_stack.free);                              \
	} else {                                                                   \
		node = PushArray(UI_BuildArena(), UI_##name_upper##Node, 1);           \
	}                                                                          \
	type old_value = state->name_lower##_stack.top->v;                         \
	node->v = new_value;                                                       \
	StackPush(state->name_lower##_stack.top, node);                            \
	state->name_lower##_stack.auto_pop = 0;                                    \
	return old_value;

#define UI_StackPopImpl(state, name_upper, name_lower)                         \
	UI_##name_upper##Node *popped = state->name_lower##_stack.top;             \
	if (popped != &state->name_lower##_nil_stack_top) {                        \
		StackPop(state->name_lower##_stack.top);                               \
		StackPush(state->name_lower##_stack.free, popped);                     \
		state->name_lower##_stack.auto_pop = 0;                                \
	}                                                                          \
	return popped->v;

#define UI_StackSetNextImpl(state, name_upper, name_lower, type, new_value)    \
	UI_##name_upper##Node *node = state->name_lower##_stack.free;              \
	if (node != 0) {                                                           \
		StackPop(state->name_lower##_stack.free);                              \
	} else {                                                                   \
		node = PushArray(UI_BuildArena(), UI_##name_upper##Node, 1);           \
	}                                                                          \
	node->v = new_value;                                                       \
	StackPush(state->name_lower##_stack.free, node);                           \
	state->name_lower##_stack.auto_pop = 1;                                    \
	return new_value;

#include "generated/ui.meta.c"
