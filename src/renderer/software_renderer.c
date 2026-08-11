#include <math.h>

#include "renderer.h"

#include "../base/base_arena.h"

typedef struct R_SoftwareWindow R_SoftwareWindow;
struct R_SoftwareWindow {
	OS_Handle window;
	Arena *arena;
	u32 *pixels;
	i32 width, height;
	R_Rect2DInst *rects;
	i32 rect_count;
};

internal_fn R_SoftwareWindow *R_SoftwareWindowFromHandle(R_Handle handle) {
	return (R_SoftwareWindow *)handle.u64[0];
}

R_Handle R_WindowEquip(OS_Handle window, i32 width, i32 height) {
	R_Handle handle = {};

	Arena *arena =
		ArenaAlloc(sizeof(R_SoftwareWindow), sizeof(R_SoftwareWindow));

	R_SoftwareWindow *sw_window = PushStruct(arena, R_SoftwareWindow);
	sw_window->window = window;
	sw_window->width = width;
	sw_window->height = height;
	sw_window->arena = arena;

	u64 size = ((u64)width * (u64)height * sizeof(u32));
	void *pixels = OS_Reserve(size);
	OS_Commit(pixels, size);
	sw_window->pixels = (u32 *)pixels;

	handle.u64[0] = (u64)sw_window;

	return handle;
}

void R_WindowUnequip(OS_Handle window, R_Handle equip) {
	R_SoftwareWindow *sw_window = R_SoftwareWindowFromHandle(equip);

	OS_Release(sw_window->pixels,
			   (u64)sw_window->width * (u64)sw_window->height * sizeof(u32));

	ArenaRelease(sw_window->arena);
}

void R_BeginFrame(void) {}

void R_EndFrame(void) {}

void R_WindowStart(R_Handle equip, i32 width, i32 height) {
	R_SoftwareWindow *sw_window = R_SoftwareWindowFromHandle(equip);

	if (width == sw_window->width && height == sw_window->height)
		return;

	OS_Release(sw_window->pixels,
			   (u64)sw_window->width * (u64)sw_window->height * sizeof(u32));

	u64 size = ((u64)width * (u64)height * sizeof(u32));
	void *pixels = OS_Reserve(size);
	OS_Commit(pixels, size);
	Assert(pixels != NULL);

	sw_window->pixels = (u32 *)pixels;
	sw_window->width = width;
	sw_window->height = height;
}

void R_WindowSubmit(R_Handle equip, R_Rect2DInst *rects, i32 rect_count) {
	R_SoftwareWindow *sw_window = R_SoftwareWindowFromHandle(equip);

	sw_window->rects = rects;
	sw_window->rect_count = rect_count;
}

void R_WindowFinish(R_Handle equip) {
	R_SoftwareWindow *sw_window = R_SoftwareWindowFromHandle(equip);

	for (i32 rect_index = 0; rect_index < sw_window->rect_count; rect_index++) {
		R_Rect2DInst *rect = sw_window->rects + rect_index;
		// TODO: terminar essa bosta aqui amanhã mesmo

		// [1] --- per-rect consts
		Vec2F32 half = {};
		half.x = (rect->dst_rect.max.x - rect->dst_rect.min.x) * 0.5f;
		half.y = (rect->dst_rect.max.y - rect->dst_rect.min.y) * 0.5f;
		Vec2F32 center = {};
		center.x = (rect->dst_rect.min.x + rect->dst_rect.max.x) * 0.5f;
		center.y = (rect->dst_rect.min.y + rect->dst_rect.max.y) * 0.5f;
		f32 radius =
			rect->corner_radii[Corner_00]; // TODO: implement gradient here
		f32 softness = rect->softness;
		Vec4F32 color = rect->colors[Corner_00];
		f32 border_thickness = rect->border_thickness;

		// [2] --- pixel bounds, clamped to window. skip if empty
		i32 x0 = Max(0.0f, (i32)floorf(rect->dst_rect.min.x));
		i32 x1 = Min((i32)sw_window->width, (i32)ceilf(rect->dst_rect.max.x));
		i32 y0 = Max(0.0f, (i32)floorf(rect->dst_rect.min.y));
		i32 y1 = Min((i32)sw_window->height, (i32)ceilf(rect->dst_rect.max.y));

		if (x1 <= x0 || y1 <= y0)
			continue;

		for (i32 y = y0; y < y1; y++) {
			for (i32 x = x0; x < x1; x++) {
				// [3] --- per pixel - calculate center, calculate it's distance
				// to the rounded box's edge

				// p adds half to be at the center of the pixel, and subtract
				// `center` to be relative to the rect center
				Vec2F32 p =
					Vec2F32Sub(Vec2F32AddF32(V2F32(x, y), 0.5f), center);

				// q measures how far we went past the rect center
				/* q = abs(p) - half + radius */
				Vec2F32 q =
					Vec2F32AddF32(Vec2F32Sub(Vec2F32Abs(p), half), radius);

				/* d = length(max(q, 0)) + min(max(q.x, q.y), 0) - radius */

				f32 term1 = Vec2F32Length(
					V2F32(Max(q.x, 0), Max(q.y, 0))); // outside distance
				f32 term2 = Min(Max(q.x, q.y), 0);	  // inside distance
				f32 d = term1 + term2 - radius;

				// [4] --- determine pixel coverage based on d
				f32 cover = 0.0f;
				if (softness > 0) {
					cover = Clamp(0.5 - d / softness, 0, 1);
				} else {
					cover = (d < 0) ? 1.0f : 0.0f;
				}

				if (rect->border_thickness > 0) {
					Vec2F32 inner_half = Vec2F32SubF32(half, border_thickness);
					f32 inner_radius = Max(radius - border_thickness, 0.0f);
				}
			}
		}
	}

	OS_PresentPixels(sw_window->window, sw_window->pixels, sw_window->width,
					 sw_window->height);
}

/*
R_WindowFinish(equip):
	sw = decode(equip)

	for each rect in sw.rects:
		# 1. CACHE per-rect constants (only vary per rect, not per pixel)
		center  = (rect.min + rect.max) / 2     # rect's midpoint, screen space
		half    = (rect.max - rect.min) / 2     # half-extents = size/2,
positionless radius  = rect.corner_radii[0]          # corner radius (all 4
equal for now) softness = rect.softness                # fuzzy-edge width in px

		# 2. BOUNDS — which pixels could this rect touch? (cheap reject)
		x0 = max(0, floor(rect.min.x));  x1 = min(win.width,  ceil(rect.max.x))
		y0 = max(0, floor(rect.min.y));  y1 = min(win.height, ceil(rect.max.y))
		if x1 <= x0 or y1 <= y0: continue          # fully off-screen → skip

		# 3. PER-PIXEL — the expensive part
		for y in [y0, y1):
			for x in [x0, x1):
				# a. put the pixel into the rect's local space (rect centered at
origin) p = (x + 0.5, y + 0.5) - center

				# b. signed distance to the rounded box (sdRoundBox)
				q = abs(p) - half + radius
				d = length(max(q, 0)) + min(max(q.x, q.y), 0) - radius
				#     d < 0 inside   d == 0 on surface   d > 0 outside

				# c. distance → coverage 0..1
				if softness > 0:
					cover = clamp(0.5 - d / softness, 0, 1)   # fuzzy gradient
				else:
					cover = (d < 0) ? 1 : 0                   # hard edge

				# d. border ring = outer fill minus inner fill
				if rect.border_thickness > 0:
					inner_half   = half   - border_thickness
					inner_radius = max(radius - border_thickness, 0)
					q_inner = abs(p) - inner_half + inner_radius
					d_inner = ...same SDF with q_inner... - inner_radius
					cover -= (d_inner < 0) ? 1 : 0            # carve out the
middle

				# e. blend into the buffer (src-over), pack 0xAARRGGBB
				src_a = cover * color.a
				out_rgb = src.rgb * src_a + dst.rgb * (1 - src_a)
				pixels[y * width + x] = pack(0xFF, out_rgb)

	OS_PresentPixels(sw.window, sw.pixels, sw.width, sw.height)
*/
