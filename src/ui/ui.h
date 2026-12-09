#ifndef UI_H
#define UI_H

#include "app/app.h"
#include "base/base_core.h"
#include "base/base_string.h"
#include "base/base_math.h"

typedef struct {
	b32 clicked;
} UI_Comm;

typedef struct {
	String label;
	Rect rect;
	Color32 background_color;
	Color32 color;
} UIBoxParams;

UI_Comm ui_draw_box_(AppState* state, UIBoxParams params);
#define ui_draw_box(...) ui_draw_box_((UIBoxParams){ __VA_ARGS__ });

#endif
