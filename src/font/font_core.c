#include "font_core.h"

u128 ui_g_mono_font_hash = {{0x722bd4ddab2e3f81, 0x5823f44d6d645746}};

root_function F_Metrics F_MetricsFromFontSize(u128 font_hash, f32 size) {
	// TODO: stub until we implement actual font rasterization and metrics
	// extraction
	F_Metrics m = {0};
	m.ascent = size * 0.8f;
	m.descent = size * -0.2f;
	m.line_gap = size * 0.2f;
	m.capital_height = size * 0.7f;
	return m;
}

root_function Vec2F32 F_DimFromString(u128 font_hash, f32 size, f32 base_align_px,
									  f32 tab_size_px, String8 string) {
	// TODO: stub until we implement actual font rasterization and metrics
	return V2(0, 0);
}

root_function void F_Init(void) {
	// TODO: no-op init until we implement actual font rasterization and metrics
	// extraction
}
