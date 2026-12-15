#ifndef UI_H
#define UI_H

#include "base/base_core.h"
#include "base/base_string.h"
#include "base/base_math.h"
#include "input/input.h"
#include "platform/platform_api.h"
#include "render/render.h"

typedef struct {
	b32 clicked; // press started and ended on this element
	b32 hovered; // mouse over this element
	b32 held; // button down, press started on this element (stays true if mouse leaves)
	b32 focused; // when a component has focus, it handles input (for ex text input)
} UI_Comm;

typedef u64 UI_Key;

typedef struct {
	u64 cursor;
	u64 mark;
	i32 preferred_x;
	b32 multiline;

	u8* data;
	u64 len;
	u64 cap;
} UI_TextEdit;

typedef struct {
	String label;
	Rect rect;
	Color32 background_color;
	Color32 background_color_hover;
	Color32 background_color_focus;
	Color32 color;
	f32 font_size;
	FontID font_id;
	UI_TextEdit* edit;
} UI_BoxParams;

typedef struct {
	RenderState* render;
	AppInput* input;
	PlatformAPI* platform;

	UI_Key hover_key;
	UI_Key hover_key_prev;
	UI_Key capture_key;
	UI_Key focus_key;
} UI_Context;

void ui_begin(UI_Context* ctx);
void ui_end(void);

UI_Comm ui_box_(const char* id, UI_BoxParams params);
#define ui_box(id, ...) ui_box_(id, (UI_BoxParams){ __VA_ARGS__ })

// TODO: handle key conflicts here
UI_Key ui_key_from_string(const char* id);

#endif
