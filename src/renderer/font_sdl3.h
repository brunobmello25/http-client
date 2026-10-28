#ifndef FONT_SDL3_H
#define FONT_SDL3_H

#include <SDL3/SDL.h>

#include "../base/base_arena.h"
#include "../os/os_core.h"
#include "font.h"

void font_init(Arena *arena, OS_File font_bytes, SDL_Renderer *renderer);
void font_draw(const TextDrawInfo *info, f32 x, f32 y);

#endif
