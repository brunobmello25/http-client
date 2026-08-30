#include "ui_draw.h"
#include "../draw/draw_core.h"
#include "ui_core.h"

root_function void UI_Draw(void) {
	for (UI_Box *box = UI_Root(), *next_box = &ui_g_nil_box; !UI_BoxIsNil(box);
		 box = next_box) {
		UI_BoxRec rec = UI_BoxRecurseDepthFirstPost(box, &ui_g_nil_box);
		next_box = rec.next;

		// push opacity
		if (box->opacity != 1.0f) {
			D_PushTransparency(1.0f - box->opacity);
		}

		// draw drop shadow
		if (box->flags & UI_BoxFlag_DrawDropShadow) {
			f32 shift = 4.0f;
			Rng2F32 shadow_rect =
				Pad2F32(Shift2F32(box->rect, V2F32(shift, shift)),
						shift * 2.0f); // TODO: understand this
			D_Rect2D(shadow_rect, .color = V4F32(0, 0, 0, 0.8f), .corner = 8.0f,
					 .softness = 6.0f);
		}

		// draw background
		if (box->flags & UI_BoxFlag_DrawBackground) {
			R_Rect2DInst *rect =
				D_Rect2D(Pad2F32(box->rect, 1)); // TODO: why pad?
			rect->colors[Corner_00] = rect->colors[Corner_01] =
				rect->colors[Corner_10] = rect->colors[Corner_11] =
					box->background_color;
			for (Corner c = Corner_00; c < Corner_COUNT; c++) {
				rect->corner_radii[c] = box->corner_radii[c];
			}
			rect->softness = 1.0f;
		}

		// hot effects
		if (box->flags & UI_BoxFlag_DrawHotEffects) {
		}
	}
}
