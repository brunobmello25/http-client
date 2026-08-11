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

		// [2] --- pixel bounds, clamped to window. skip if empty
		i32 x0 = Max(0.0f, (i32)floorf(rect->dst_rect.min.x));
		i32 x1 = Min((i32)sw_window->width, (i32)ceilf(rect->dst_rect.max.x));
		i32 y0 = Max(0.0f, (i32)floorf(rect->dst_rect.min.y));
		i32 y1 = Min((i32)sw_window->height, (i32)ceilf(rect->dst_rect.max.y));

		if (x1 <= x0 || y1 <= y0)
			continue;

		for (i32 y = y0; y < y1; y++) {
			for (i32 x = x0; x < x1; x++) {
			}
		}
	}

	OS_PresentPixels(sw_window->window, sw_window->pixels, sw_window->width,
					 sw_window->height);
}
