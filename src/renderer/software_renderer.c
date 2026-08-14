#include <math.h>

#include "renderer.h"

#include "../base/base_arena.h"

typedef struct R_SoftwareWindow R_SoftwareWindow;
struct R_SoftwareWindow {
	OS_Handle window;
	Arena *arena;
	u32 *pixels;
	i32 width, height;
	R_PassList *passes;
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

	if (width != sw_window->width || height != sw_window->height) {
		OS_Release(sw_window->pixels, (u64)sw_window->width *
										  (u64)sw_window->height * sizeof(u32));

		u64 size = ((u64)width * (u64)height * sizeof(u32));
		void *pixels = OS_Reserve(size);
		OS_Commit(pixels, size);
		// TODO: handle this gracefully, maybe resize the window back or
		// something and only release the old memory after the new allocation is
		// done
		Assert(pixels != NULL);

		sw_window->pixels = (u32 *)pixels;
		sw_window->width = width;
		sw_window->height = height;
	}
}

void R_WindowSubmit(R_Handle equip, R_PassList *passes) {
	R_SoftwareWindow *sw_window = R_SoftwareWindowFromHandle(equip);

	sw_window->passes = passes;
}

internal_fn Vec4F32 Vec4F32FromPacked(u32 packed) {
	// packed 0xAARRGGBB

	Vec4F32 result = {};
	result.r = ((packed & 0x00FF0000) >> 16) / 255.0f;
	result.g = ((packed & 0x0000FF00) >> 8) / 255.0f;
	result.b = ((packed & 0x000000FF)) / 255.0f;
	result.a = 1.0f; // TODO: alpha is always 1.0f for now on a packed pixel
					 // data. alpha is only used for blending on the software
					 // rasterizer. Consider if i want to revisit this
	return result;
}

internal_fn u32 PackedFromVec4F32(Vec4F32 vec) {
	// packed 0xAARRGGBB
	u32 result = 0;
	result |= (u32)(Clamp(vec.a, 0.0f, 1.0f) * 255.0f) << 24;
	result |= (u32)(Clamp(vec.r, 0.0f, 1.0f) * 255.0f) << 16;
	result |= (u32)(Clamp(vec.g, 0.0f, 1.0f) * 255.0f) << 8;
	result |= (u32)(Clamp(vec.b, 0.0f, 1.0f) * 255.0f);
	return result;
}

void R_WindowFinish(R_Handle equip) {
	R_SoftwareWindow *sw_window = R_SoftwareWindowFromHandle(equip);

	for (i32 rect_index = 0; rect_index < sw_window->rect_count; rect_index++) {
		R_Rect2DInst *rect = sw_window->rects + rect_index;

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

		// TODO: estudar melhor essa etapa
		// de rasterization quando eu tiver saco
		// novamente pra essa merda
		for (i32 y = y0; y < y1; y++) {
			for (i32 x = x0; x < x1; x++) {
				u32 *pixel = sw_window->pixels + (y * sw_window->width + x);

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

				// [5] --- if border thickness is > 0, calculate inner coverage
				// and subtract it from the outer coverage
				if (rect->border_thickness > 0) {
					Vec2F32 inner_half = Vec2F32SubF32(half, border_thickness);
					f32 inner_radius = Max(radius - border_thickness, 0.0f);

					Vec2F32 q_inner = Vec2F32AddF32(
						Vec2F32Sub(Vec2F32Abs(p), inner_half), inner_radius);

					f32 term1_inner = Vec2F32Length(
						V2F32(Max(q_inner.x, 0), Max(q_inner.y, 0)));
					f32 term2_inner = Min(Max(q_inner.x, q_inner.y), 0);
					f32 d_inner = term1_inner + term2_inner - inner_radius;
					f32 cover_inner = (d_inner < 0) ? 1.0f : 0.0f;
					cover = cover - cover_inner;
				}

				// [6] --- blend into the buffer (src-over), pack 0xAARRGGBB
				f32 src_a = cover * color.a;
				/* out = color * src_a + dst * (1.0f - src_a); */
				Vec4F32 dst = Vec4F32FromPacked(*pixel);
				Vec4F32 out = Vec4F32Add(Vec4F32Scale(color, src_a),
										 Vec4F32Scale(dst, 1.0f - src_a));
				*pixel = PackedFromVec4F32(out);
			}
		}
	}

	OS_PresentPixels(sw_window->window, sw_window->pixels, sw_window->width,
					 sw_window->height);
}

R_Pass *R_PassListPush(Arena *arena, R_PassList *list, R_PassKind pass_kind) {
	R_Pass *pass = PushStruct(arena, R_Pass);
	pass->kind = pass_kind;
	switch (pass_kind) {
	case R_PassKind_UI: {
		pass->params_ui = PushStruct(arena, R_PassParams_UI);
	} break;
	case R_PassKind_COUNT:
	case R_PassKind_NULL: {
	} break;
	}

	R_PassNode *node = PushStruct(arena, R_PassNode);
	node->v = *pass;

	if (list->count == 0) {
		list->first = node;
		list->last = node;
	} else {
		list->last->next = node;
		list->last = node;
	}
	list->count++;

	return pass;
}

/* 1. Look at list->last. If it's null or has no room, we need more
 * space.[27;5;106~2. Probe: ArenaPush(arena, instance_size, 8) — "pretend to
 * allocate one more instance, see where it lands".[27;5;106~3. Compute where
 * the batch's block currently ends: batch->value + instance_size *
 * instance_capacity.[27;5;106~4. Compare addresses. Equal -> the probe IS the
 * natural continuation of the block -> absorb it: capacity += 1, keep the
 * allocation. Not equal (or no batch) -> discard the probe and make a real new
 * batch.[27;5;106~5. Either way, the instance slot is now available: result =
 * batch->value + instance_count * instance_size.[27;5;106~6. Bump counters:
 * batch instance_count/byte_count, list instance_count/byte_count. The caller
 * writes the rect into the returned pointer. */
void *R_BatchListPush(Arena *arena, R_BatchList *list, u64 capacity,
					  u64 instance_size) {
	R_Batch *last = list->last;
	if (last == NULL || last->byte_count >= last->byte_capacity) {
	}
}
