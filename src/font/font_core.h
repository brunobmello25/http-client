#ifndef FONT_CORE_H
#define FONT_CORE_H

#include "../base/base_core.h"
#include "../base/base_math.h"
#include "../base/base_string.h"

extern u128 ui_g_mono_font_hash;

typedef u32 F_RasterFlags;
enum { // TODO: clang format this
	F_RasterFlag_Smooth = (1 << 0),
	F_RasterFlag_Hinted = (1 << 1),
};

typedef struct F_Metrics F_Metrics;
struct F_Metrics {
	f32 ascent;
	f32 descent;
	f32 line_gap;
	f32 capital_height;
};

root_function F_Metrics F_MetricsFromFontSize(u128 font_hash, f32 size);

root_function Vec2F32 F_DimFromString(u128 font_hash, f32 size, f32 base_align_px,
									  f32 tab_size_px, String8 string);

root_function void F_Init(void);

#endif
