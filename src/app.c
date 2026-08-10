#include "app.h"

i32 app_update_and_render(R_Rect2DInst *rects, i32 max_rects, i32 width,
						  i32 height) {
	i32 count = 0;

	// Rect 0: full-screen background (the renderer clears, but let's color it)
	if (count < max_rects) {
		R_Rect2DInst *r = &rects[count++];
		r->dst_rect = (Rng2F32){.x0 = 0, .y0 = 0, .x1 = width, .y1 = height};
		for (Corner c = Corner_00; c < Corner_COUNT; c++) {
			r->colors[c] = (Vec4F32){.r = 0.08f,
									 .g = 0.08f,
									 .b = 0.10f,
									 .a = 1.0f}; // dark gray, fully opaque
		}
		r->corner_radii[Corner_00] = r->corner_radii[Corner_01] =
			r->corner_radii[Corner_10] = r->corner_radii[Corner_11] = 0.0f;
		r->softness = 0.0f;
		r->border_thickness = 0.0f;
	}

	// Rect 1: a big rounded, fuzzy panel — exercises corner_radii + softness
	if (count < max_rects) {
		f32 margin = 100.0f;
		R_Rect2DInst *r = &rects[count++];
		r->dst_rect = (Rng2F32){.x0 = margin,
								.y0 = margin,
								.x1 = width - margin,
								.y1 = height - margin};
		for (Corner c = Corner_00; c < Corner_COUNT; c++) {
			r->colors[c] = (Vec4F32){.r = 0.85f,
									 .g = 0.50f,
									 .b = 0.18f,
									 .a = 1.0f}; // orange, opaque
		}
		r->corner_radii[Corner_00] = r->corner_radii[Corner_01] =
			r->corner_radii[Corner_10] = r->corner_radii[Corner_11] = 30.0f;
		r->softness = 2.0f; // <-- the "fuzzy edge"
		r->border_thickness = 0.0f;
	}

	// Rect 2: a small outlined box — exercises border_thickness
	if (count < max_rects) {
		R_Rect2DInst *r = &rects[count++];
		r->dst_rect = (Rng2F32){.x0 = 250, .y0 = 250, .x1 = 400, .y1 = 320};
		for (Corner c = Corner_00; c < Corner_COUNT; c++) {
			r->colors[c] = (Vec4F32){
				.r = 1.0f, .g = 1.0f, .b = 1.0f, .a = 1.0f}; // white outline
		}
		r->corner_radii[Corner_00] = r->corner_radii[Corner_01] =
			r->corner_radii[Corner_10] = r->corner_radii[Corner_11] = 10.0f;
		r->softness = 1.0f;
		r->border_thickness =
			4.0f; // <-- draws a border instead of a filled box
	}

	return count;
}
