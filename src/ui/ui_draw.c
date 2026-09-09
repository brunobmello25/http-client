#include "ui_draw.h"
#include "../draw/draw_core.h"
#include "ui_core.h"

root_function void UI_Draw(void) {
	for (UI_Box *box = UI_Root(), *next_box = &ui_g_nil_box; !UI_BoxIsNil(box);
		 box = next_box) {
		UI_BoxRec rec = UI_BoxRecurseDepthFirstPost(box, &ui_g_nil_box);
		next_box = rec.next;

		// --- PUSH current box props
		if (box->flags & UI_BoxFlag_Disabled)
			D_PushTransparency(0.5f);
		if (box->opacity != 1.0f)
			D_PushTransparency(1.0f - box->opacity);

		// --- DRAW THIS BOX STUFF
		{
			// draw drop shadow
			if (box->flags & UI_BoxFlag_DrawDropShadow) {
				f32 shift = 4.0f;
				Rng2F32 shadow_rect =
					Pad2F32(Shift2F32(box->rect, V2F32(shift, shift)),
							shift * 2.0f); // TODO: understand this
				D_Rect2D(shadow_rect, .color = V4F32(0, 0, 0, 0.8f),
						 .corner = 8.0f, .softness = 6.0f);
			}

			// draw background (PADDED)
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
				f32 t = box->hot_t;
				if (t > 0.0f) {
					Vec4F32 color =
						V4F32(1.0f, 1.0f, 1.0f, t * 0.15f); // bright overlay
					D_Rect2D(
						box->rect, .color = color,
						.radius =
							box->corner_radii[0], // TODO: using first radii for
												  // now. improve this later
						.soft = 1.0f, .thickness = 0.0f);
				}
			}

			// active effects
			if (box->flags & UI_BoxFlag_DrawActiveEffects) {
				f32 t = box->active_t;
				if (t > 0.0f) {
					Vec4F32 color =
						V4F32(0.0f, 0.0f, 0.0f, t * 0.3f); // dark overlay
					D_Rect2D(
						box->rect, .color = color,
						.radius =
							box->corner_radii[0], // TODO: using first radii for
												  // now. improve this later
						.soft = 1.0f, .thickness = 0.0f);
				}

				// TODO: extra bright border ring if hot
			}

			// border (UNPADDED)
			if (box->flags & UI_BoxFlag_DrawBorder &&
				box->border_thickness > 0.0f) {
				D_Rect2D(
					Pad2F32(box->rect, 1), .color = box->border_color,
					.radius =
						box->corner_radii[0], // TODO: using first radii for
											  // now. improve this later
					.soft = 1.0f, .thickness = box->border_thickness);
			}
		}

		// clip
		if (box->flags & UI_BoxFlag_Clip) {
			Rng2F32 clip = box->rect;
			Rng2F32 parent_clip = D_TopClip();
			if (parent_clip.x1 > parent_clip.x0 ||
				parent_clip.y1 > parent_clip.y0) {
				clip = Rng2F32Intersect(clip, parent_clip);
			}
			D_PushClip(clip);
		}

		// --- POP phase (only at leaf) ---
		if (rec.push_count == 0) {
			for (UI_Box *p = box; !UI_BoxIsNil(p) && p != next_box;
				 p = p->parent) {

				if (p->flags & UI_BoxFlag_Clip)
					D_PopClip();
				if (p->flags & UI_BoxFlag_Disabled)
					D_PopTransparency();
				if (p->opacity != 1.0f)
					D_PopTransparency();
				// draw disabled overlay here
				if (p->flags & UI_BoxFlag_Disabled && p->disabled_t > 0.01f) {
					D_Rect2D(p->rect,
							 .color = V4F32(0, 0, 0, 0.6f * p->disabled_t),
							 .radius = p->corner_radii[0], .soft = 1.0f,
							 .thickness = 0);
				}
			}
		}
	}
}
