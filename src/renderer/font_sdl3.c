#include "font_sdl3.h"

#include "../base/base_arena.h"
#include "../base/base_core.h"
#include "../os/os_core.h"

#include <SDL3/SDL.h>
#include <math.h>

#define STB_TRUETYPE_IMPLEMENTATION
#include <stb_truetype.h>

typedef struct {
	b32 valid;
	i32 x, y, w, h;
	i32 xoff, yoff;
	f32 advance;
} Glyph;

typedef struct {
	b32 initialized;
	i32 pixel_height;
	Arena *arena;
	stbtt_fontinfo font; // points into the font bytes, which live in `arena`
	SDL_Renderer *renderer;
	f32 scale, ascent, line_height;
	SDL_Texture *texture;
	Glyph glyphs[128]; // indexed by ASCII codepoints. TODO: support utf-8
					   // eventually
	i32 shelf_x, shelf_y, shelf_h;
	i32 atlas_w, atlas_h;
	i32 metrics_px;
} FontAtlas;

static FontAtlas font_atlas = {0};

void font_init(Arena *arena, OS_File font_bytes, SDL_Renderer *renderer) {
	if (font_atlas.initialized)
		return;

	font_atlas.arena = arena;
	font_atlas.renderer = renderer;

	i32 offset = stbtt_GetFontOffsetForIndex(font_bytes.bytes, 0);
	if (!stbtt_InitFont(&font_atlas.font, font_bytes.bytes, offset)) {
		SDL_Log("font_init: failed to parse font");
		Assert(!"failed to init stb font");
		return;
	}

	font_atlas.initialized = 1;
}

// Metrics are needed during layout, before anything is drawn, so they are
// computed separately from the atlas upload.
static void font_set_size(i32 px) {
	if (!font_atlas.initialized || font_atlas.metrics_px == px)
		return;

	f32 scale = stbtt_ScaleForMappingEmToPixels(&font_atlas.font, px);

	i32 ascent, descent, line_gap;
	stbtt_GetFontVMetrics(&font_atlas.font, &ascent, &descent, &line_gap);

	font_atlas.ascent = scale * ascent;
	font_atlas.line_height = (ascent - descent + line_gap) * scale;
	font_atlas.scale = scale;

	MemoryZero(font_atlas.glyphs, sizeof(font_atlas.glyphs));

	for (u8 cp = ' '; cp <= '~'; cp += 1) {
		i32 adv, lsb;
		stbtt_GetCodepointHMetrics(&font_atlas.font, cp, &adv, &lsb);
		font_atlas.glyphs[cp].advance = scale * adv;
	}

	font_atlas.metrics_px = px;
}

// Rasterizes the atlas at `px`. Called at draw time, when the renderer is
// available.
static void font_build_atlas(i32 px) {
	if (font_atlas.texture && font_atlas.pixel_height == px)
		return;

	if (font_atlas.texture)
		SDL_DestroyTexture(font_atlas.texture);

	font_atlas.shelf_x = font_atlas.shelf_y = font_atlas.shelf_h = 0;
	font_atlas.atlas_w = font_atlas.atlas_h = 256;

	font_set_size(px);

	Temp temp = TempBegin(font_atlas.arena);

	i32 atlas_memory_size = font_atlas.atlas_w * font_atlas.atlas_h * 4;
	u8 *atlas_memory = PushBytesNonZero(temp.arena, atlas_memory_size);
	MemorySet(atlas_memory, 0xFF, atlas_memory_size);

	for (u8 cp = ' '; cp <= '~'; cp += 1) {
		i32 w, h, xoff, yoff;
		u8 *bmp = stbtt_GetCodepointBitmap(
			&font_atlas.font, 0, font_atlas.scale, cp, &w, &h, &xoff, &yoff);

		if (w <= 0 || h <= 0) {
			continue;
		}

		if (font_atlas.shelf_x + w > font_atlas.atlas_w) {
			font_atlas.shelf_x = 0;
			font_atlas.shelf_y += font_atlas.shelf_h;
			font_atlas.shelf_h = 0;
		}

		if (font_atlas.shelf_y + h > font_atlas.atlas_h) {
			SDL_Log("overflowing atlas height");
			Assert(!"overflowing atlas height");
			break;
		}

		font_atlas.glyphs[cp].x = font_atlas.shelf_x;
		font_atlas.glyphs[cp].y = font_atlas.shelf_y;
		font_atlas.glyphs[cp].w = w;
		font_atlas.glyphs[cp].h = h;
		font_atlas.glyphs[cp].xoff = xoff;
		font_atlas.glyphs[cp].yoff = yoff;
		font_atlas.glyphs[cp].valid = 1;

		i32 gx = font_atlas.glyphs[cp].x;
		i32 gy = font_atlas.glyphs[cp].y;
		i32 atlas_w = font_atlas.atlas_w;
		for (i32 row = 0; row < h; row += 1) {
			for (i32 col = 0; col < w; col += 1) {
				atlas_memory[((gy + row) * atlas_w + (gx + col)) * 4 + 3] =
					bmp[row * w + col];
			}
		}
		stbtt_FreeBitmap(bmp, 0);

		font_atlas.shelf_x += w;
		font_atlas.shelf_h = Max(font_atlas.shelf_h, h);
	}

	SDL_Texture *texture = SDL_CreateTexture(
		font_atlas.renderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC,
		font_atlas.atlas_w, font_atlas.atlas_h);
	SDL_UpdateTexture(texture, 0, atlas_memory, font_atlas.atlas_w * 4);
	SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_BLEND);
	SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST);

	font_atlas.texture = texture;
	font_atlas.pixel_height = px;

	TempEnd(temp);
}

void font_draw(const TextDrawInfo *info, f32 origin_x, f32 origin_y) {
	if (!font_atlas.initialized)
		return;
	font_build_atlas(info->font_size);

	SDL_Renderer *r = font_atlas.renderer;

	SDL_SetTextureColorMod(font_atlas.texture, info->color.r, info->color.g,
						   info->color.b);
	SDL_SetTextureAlphaMod(font_atlas.texture, info->color.a);

	i32 pen_x = (i32)roundf(origin_x);
	i32 caret_x = pen_x;
	i32 baseline_y = (i32)roundf(origin_y + font_atlas.ascent);
	for (i32 byte_index = 0; byte_index < info->length; byte_index += 1) {
		u8 c = info->text[byte_index];

		if (byte_index == info->caret)
			caret_x = pen_x;

		if (c < ' ' || c > '~')
			continue;

		Glyph *glyph = &font_atlas.glyphs[c];

		if (glyph->valid) {
			SDL_FRect src = {glyph->x, glyph->y, glyph->w, glyph->h};
			i32 draw_x = pen_x + glyph->xoff;
			SDL_FRect dst = {draw_x, baseline_y + glyph->yoff, glyph->w,
							 glyph->h};
			SDL_RenderTexture(r, font_atlas.texture, &src, &dst);
		}

		pen_x += (i32)roundf(glyph->advance);
	}
	if (info->caret >= info->length)
		caret_x = pen_x;

	SDL_SetRenderDrawColor(r, info->color.r, info->color.g, info->color.b,
						   info->color.a);
	if (info->caret != -1) {
		SDL_FRect caret_rect = {0};
		caret_rect.w = 1;
		caret_rect.h = text_line_height(info->font_size);
		caret_rect.x = caret_x;
		caret_rect.y = origin_y;
		SDL_RenderFillRect(r, &caret_rect);
	}
}

i32 text_measure_width(const char *s, i32 len, i32 font_size) {
	if (!font_atlas.initialized)
		return 0;

	font_set_size(font_size);

	i32 result = 0;

	for (i32 char_index = 0; char_index < len; char_index += 1) {
		u8 ch = s[char_index];

		if (ch < ' ' || ch > '~')
			continue;

		result += (i32)roundf(font_atlas.glyphs[ch].advance);
	}

	return result;
}

i32 text_line_height(i32 font_size) {
	if (!font_atlas.initialized)
		return 0;

	font_set_size(font_size);

	return (i32)roundf(font_atlas.line_height);
}

i32 text_index_at_point(const char *str, i32 len, i32 font_size, f32 x, f32 y) {
	// TODO: support multiline
	UNUSED(y);

	if (!font_atlas.initialized)
		return 0;

	font_set_size(font_size);

	i32 pen_x = 0;
	for (i32 i = 0; i < len; i += 1) {
		u8 ch = str[i];
		if (ch < ' ' || ch > '~') {
			continue;
		}

		i32 advance = (i32)roundf(font_atlas.glyphs[ch].advance);

		if (x < pen_x + advance * 0.5f) {
			return i;
		}

		pen_x += advance;
	}

	return len;
}
