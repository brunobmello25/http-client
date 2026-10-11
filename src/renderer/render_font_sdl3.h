#ifndef RENDER_FONT_SDL3_H
#define RENDER_FONT_SDL3_H

#include <SDL3/SDL.h>

#include "../base/base_core.h"
#include "../text/text_draw.h"

void font_atlas_draw(SDL_Renderer *r, const Text_DrawInfo *info, f32 x, f32 y);

#endif
