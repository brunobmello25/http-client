#include "app.h"
#include "base/base_math.h"
#include "draw/draw_core.h"

void app_update_and_render(D_Bucket *bucket, i32 width, i32 height) {
	// Rect 0: full-screen background (the renderer clears, but let's color it)
	D_Rect2D(R2F32P(0, 0, width, height),
			 .color = V4F32(0.08f, 0.08f, 0.10f, 1.0f), .radius = 0.0f,
			 .soft = 0.0f, .thickness = 0.0f);

	// Rect 1: a big rounded, fuzzy panel — exercises corner_radii + softness
	f32 margin = 100.0f;
	Rng2F32 cliprect = R2F32P(margin, margin, width - margin, height - margin);
	D_PushClipRect(cliprect);
	D_PushTransparency(0.5f);
	D_Rect2D(cliprect, .color = V4F32(0.85f, 0.50f, 0.18f, 1.0f),
			 .radius = 30.0f, .soft = 2.0f, .thickness = 0.0f);
	D_PopTransparency();

	// Rect 2: a small outlined box — exercises border_thickness
	D_Rect2D(R2F32P(250, 250, 500, 450), .color = V4F32(1.0f, 1.0f, 1.0f, 1.0f),
			 .radius = 10.0f, .soft = 1.0f, .thickness = 4.0f);

	D_PopClipRect();
}
