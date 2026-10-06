#ifndef UI_TEXT_H
#define UI_TEXT_H

#include "../base/base_arena.h"
#include "../base/base_core.h"
#include "../base/base_string.h"

#include "clay.h"

typedef struct UI_TextLayout UI_TextLayout;

typedef struct {
	void *user_data;
	UI_TextLayout *(*create)(Arena *arena, String text, i32 font_size, f32 wrap_width);
	void (*update)(UI_TextLayout *, String text, f32 wrap_width);
	Clay_Vector2 (*measure)(UI_TextLayout *);
	Clay_BoundingBox (*caret_rect)(UI_TextLayout *, i32 byte_offset);
	i32 (*hit_text)(UI_TextLayout *, Clay_Vector2 point);
	i32 (*selection_rects)(
	UI_TextLayout *, i32 start, i32 end, Clay_BoundingBox *out, i32 capacity);
} UI_TextBackend;

#endif
