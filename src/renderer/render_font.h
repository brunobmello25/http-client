#ifndef RENDER_FONT_H
#define RENDER_FONT_H

#include "../base/base_arena.h"
#include "../os/os_core.h"

void font_atlas_init(Arena *arena, OS_File font_bytes);
i32 text_measure_width(const char *s, i32 len, i32 font_size);
i32 text_line_height(i32 font_size);

#endif
