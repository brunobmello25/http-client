#ifndef FONT_H
#define FONT_H

#include "../base/base_core.h"
#include "clay.h"

// Payload passed to the platform renderer through a Clay custom element.
typedef struct {
	const char *text;
	i32 length;
	i32 font_size;
	Clay_Color color;
	i32 caret; // byte offset; -1 hides it
} TextDrawInfo;

// Defined by the platform font module (font_sdl3.c). app.so resolves these at
// dlopen time through -rdynamic.
i32 text_measure_width(const char *s, i32 len, i32 font_size);
i32 text_index_at_point(const char *str, i32 len, i32 font_size, f32 x, f32 y);
i32 text_line_height(i32 font_size);

#endif
