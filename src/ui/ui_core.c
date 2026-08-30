#include "ui_core.h"

global UI_Box ui_g_nil_box = {
	.first = &ui_g_nil_box,
	.last = &ui_g_nil_box,
	.next = &ui_g_nil_box,
	.prev = &ui_g_nil_box,
	.parent = &ui_g_nil_box,
	.child_count = 0,
	.key = {{0}},
	.flags = 0,
	.pref_size = {{0, 0}},
	.child_layout_axis = Axis2_X,
	.hover_cursor = OS_CursorKind_Null,
	.opacity = 1.f,
};

per_thread UI_State *ui_state = 0;

root_function UI_Key UI_KeyZero(void) {
	UI_Key result = {0};
	return result;
}

root_function b32 UI_KeyMatch(UI_Key a, UI_Key b) {
	return a.u64[0] == b.u64[0];
}

root_function Arena *UI_BuildArena(void) { return ui_state->build_arenas[0]; }

root_function Arena *UI_PushArena(void) { return ui_state->build_arenas[0]; }

root_function void UI_BeginFrame(Vec2I64 root_dim) {
	// TODO: swap arenas, reset frame state
}

root_function void UI_EndFrame(void) {
	// TODO: arena clear, reset state
}

root_function void UI_BeginBuild(Arena *arena, Vec2I64 root_dim) {
	// TODO: setup build arena, init root box
}

root_function void UI_EndBuild(void) {
	// TODO: finalize box tree
}

root_function UI_Box *UI_BoxMake(UI_Key key, UI_BoxFlags flags) {
	// TODO: allocate from table, set key + flags, push onto current parent
	return &ui_g_nil_box;
}

root_function b32 UI_BoxIsNil(UI_Box *box) { return box == &ui_g_nil_box; }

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
