#ifndef RENDER_FONT_H
#define RENDER_FONT_H

#include "../base/base_arena.h"
#include "../os/os_core.h"
#include "../text/text_draw.h"
#include <SDL3/SDL.h>

void font_atlas_init(Arena *arena, OS_File font_bytes);
void font_atlas_draw(SDL_Renderer *r, const Text_DrawInfo *info, f32 x, f32 y);

#endif
