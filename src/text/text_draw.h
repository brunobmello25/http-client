#ifndef TEXT_DRAW_H
#define TEXT_DRAW_H

#include "../base/base_core.h"
#include "clay.h"

typedef struct {
	const char *text;
	i32 length;
	i32 font_size;
	Clay_Color color;
	i32 caret;
} Text_DrawInfo;

#endif
