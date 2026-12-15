#ifndef UI_H
#define UI_H

#include "base/base_core.h"
#include "base/base_string.h"
#include "base/base_math.h"
#include "input/input.h"
#include "render/render.h"

typedef struct {
	b32 clicked; // press started and ended on this element
	b32 hovered; // mouse over this element
	b32 held; // button down, press started on this element (stays true if mouse leaves)
} UI_Comm;

typedef u64 UI_Key;

typedef struct {
	String label;
	Rect rect;
	Color32 background_color;
	Color32 background_color_hover;
	Color32 color;
	f32 font_size;
} UIBoxParams;

typedef struct {
	RenderState* render;
	AppInput* input;
	UI_Key hover_key;
	UI_Key hover_key_prev;
	UI_Key capture_key;
} UI_Context;

void ui_begin(UI_Context* ctx);
void ui_end(void);

UI_Comm ui_box_(const char* id, UIBoxParams params);
#define ui_box(id, ...) ui_box_(id, (UIBoxParams){ __VA_ARGS__ })

UI_Key ui_key_from_string(const char* id);

#endif
