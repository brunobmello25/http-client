#ifndef PLATFORM_API_H
#define PLATFORM_API_H

#include "base/base_arena.h"
#include "base/base_math.h"
#include "base/base_string.h"
#include "render/render.h"

#define PLATFORM_MEASURE_TEXT(name) \
	Vec2 name(Arena* arena, FontID fontid, String text, f32 font_size)
typedef PLATFORM_MEASURE_TEXT(platform_measure_text_fn);

typedef struct {
	platform_measure_text_fn* measure_text;
} PlatformAPI;


#endif
