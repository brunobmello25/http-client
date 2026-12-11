#ifndef UI_H
#define UI_H

#include "base/base_core.h"
#include "base/base_string.h"
#include "base/base_math.h"
#include "input/input.h"
#include "render/render.h"

typedef struct {
	b32 clicked;
	b32 hovered;
	b32 pressed;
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
	UI_Key hot_key;
	UI_Key active_key;
} UI_Context;

void ui_begin(UI_Context* ctx);

UI_Comm ui_box_(const char* id, UIBoxParams params);
#define ui_box(id, ...) ui_box_(id, (UIBoxParams){ __VA_ARGS__ })

UI_Key ui_key_from_string(const char* id);

#endif
