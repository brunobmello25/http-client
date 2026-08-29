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

root_function R_SoftwareWindow *R_SoftwareWindowFromHandle(R_Handle handle) {
	return (R_SoftwareWindow *)handle.u64[0];
}

root_function R_Handle R_WindowEquip(OS_Handle window, i32 width, i32 height) {
	R_Handle handle = {0};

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

root_function void R_WindowUnequip(OS_Handle window, R_Handle equip) {
	R_SoftwareWindow *sw_window = R_SoftwareWindowFromHandle(equip);

	OS_Release(sw_window->pixels,
			   (u64)sw_window->width * (u64)sw_window->height * sizeof(u32));

	ArenaRelease(sw_window->arena);
}

root_function void R_BeginFrame(void) {}

root_function void R_EndFrame(void) {}

root_function void R_WindowStart(R_Handle equip, i32 width, i32 height) {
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

root_function void R_WindowSubmit(R_Handle equip, R_PassList *passes) {
	R_SoftwareWindow *sw_window = R_SoftwareWindowFromHandle(equip);

	sw_window->passes = passes;
}

root_function Vec4F32 Vec4F32FromPacked(u32 packed) {
	// packed 0xAARRGGBB

	Vec4F32 result = {0};
	result.r = ((packed & 0x00FF0000) >> 16) / 255.0f;
	result.g = ((packed & 0x0000FF00) >> 8) / 255.0f;
	result.b = ((packed & 0x000000FF)) / 255.0f;
	result.a = 1.0f; // TODO: alpha is always 1.0f for now on a packed pixel
					 // data. alpha is only used for blending on the software
					 // rasterizer. Consider if i want to revisit this
	return result;
}

root_function u32 PackedFromVec4F32(Vec4F32 vec) {
	// packed 0xAARRGGBB
	u32 result = 0;
	result |= (u32)(Clamp(vec.a, 0.0f, 1.0f) * 255.0f) << 24;
	result |= (u32)(Clamp(vec.r, 0.0f, 1.0f) * 255.0f) << 16;
	result |= (u32)(Clamp(vec.g, 0.0f, 1.0f) * 255.0f) << 8;
	result |= (u32)(Clamp(vec.b, 0.0f, 1.0f) * 255.0f);
	return result;
}

root_function void R_WindowFinish(R_Handle equip) {
	R_SoftwareWindow *sw_window = R_SoftwareWindowFromHandle(equip);

	R_PassNode *pass_node = sw_window->passes->first;
	while (pass_node) {
		R_Pass *pass = &pass_node->v;

		switch (pass->kind) {
		case R_PassKind_UI: {
			R_BatchGroup2DNode *batchgroup_node = pass->params_ui->rects.first;

			while (batchgroup_node) {

				R_Batch *batch = batchgroup_node->batches.first;
				R_BatchGroup2DParams params = batchgroup_node->params;

				while (batch) {
					for (i32 rect_index = 0; rect_index < batch->instance_count;
						 rect_index++) {
						R_Rect2DInst *rect =
							((R_Rect2DInst *)batch->value) + rect_index;

						// [1] --- per-rect consts
						Vec2F32 half = {0};
						half.x = (rect->dst_rect.max.x - rect->dst_rect.min.x) *
								 0.5f;
						half.y = (rect->dst_rect.max.y - rect->dst_rect.min.y) *
								 0.5f;
						Vec2F32 center = {0};
						center.x =
							(rect->dst_rect.min.x + rect->dst_rect.max.x) *
							0.5f;
						center.y =
							(rect->dst_rect.min.y + rect->dst_rect.max.y) *
							0.5f;
						f32 radius =
							rect->corner_radii[Corner_00]; // TODO: implement
														   // gradient here
						f32 softness = rect->softness;
						Vec4F32 color = rect->colors[Corner_00];
						f32 border_thickness = rect->border_thickness;

						// [2] --- pixel bounds, clamped to clamp params
						// clipped by clip context first
						f32 c_x0 = Max(rect->dst_rect.x0, params.clip.x0);
						f32 c_y0 = Max(rect->dst_rect.y0, params.clip.y0);
						f32 c_x1 = Min(rect->dst_rect.x1, params.clip.x1);
						f32 c_y1 = Min(rect->dst_rect.y1, params.clip.y1);
						// then get proper bounds with ceil and floor, and clamp
						// them to the window dimensions in case clip context is
						// not defined (min is minvalue and max is maxvalue)
						i32 x0 = Clamp(floorf(c_x0), 0.0f, sw_window->width);
						i32 y0 = Clamp(floorf(c_y0), 0.0f, sw_window->height);
						i32 x1 = Clamp(ceilf(c_x1), 0.0f, sw_window->width);
						i32 y1 = Clamp(ceilf(c_y1), 0.0f, sw_window->height);

						if (x1 <= x0 || y1 <= y0)
							continue;

						// TODO: estudar melhor essa etapa
						// de rasterization quando eu tiver saco
						// novamente pra essa merda
						for (i32 y = y0; y < y1; y++) {
							for (i32 x = x0; x < x1; x++) {
								u32 *pixel = sw_window->pixels +
											 (y * sw_window->width + x);

								// [3] --- per pixel - calculate center,
								// calculate it's distance to the rounded box's
								// edge

								// p adds half to be at the center of the pixel,
								// and subtract `center` to be relative to the
								// rect center
								Vec2F32 p = Vec2F32Sub(
									Vec2F32AddF32(V2F32(x, y), 0.5f), center);

								// q measures how far we went past the rect
								// center
								/* q = abs(p) - half + radius */
								Vec2F32 q = Vec2F32AddF32(
									Vec2F32Sub(Vec2F32Abs(p), half), radius);

								/* d = length(max(q, 0)) + min(max(q.x, q.y), 0)
								 * - radius */

								f32 term1 = Vec2F32Length(
									V2F32(Max(q.x, 0),
										  Max(q.y, 0))); // outside distance
								f32 term2 =
									Min(Max(q.x, q.y), 0); // inside distance
								f32 d = term1 + term2 - radius;

								// [4] --- determine pixel coverage based on d
								f32 cover = 0.0f;
								if (softness > 0) {
									cover = Clamp(0.5 - d / softness, 0, 1);
								} else {
									cover = (d < 0) ? 1.0f : 0.0f;
								}

								// [5] --- if border thickness is > 0, calculate
								// inner coverage and subtract it from the outer
								// coverage
								if (rect->border_thickness > 0) {
									Vec2F32 inner_half =
										Vec2F32SubF32(half, border_thickness);
									f32 inner_radius =
										Max(radius - border_thickness, 0.0f);

									Vec2F32 q_inner = Vec2F32AddF32(
										Vec2F32Sub(Vec2F32Abs(p), inner_half),
										inner_radius);

									f32 term1_inner = Vec2F32Length(V2F32(
										Max(q_inner.x, 0), Max(q_inner.y, 0)));
									f32 term2_inner =
										Min(Max(q_inner.x, q_inner.y), 0);
									f32 d_inner = term1_inner + term2_inner -
												  inner_radius;
									f32 cover_inner =
										(d_inner < 0) ? 1.0f : 0.0f;
									cover = cover - cover_inner;
								}

								// [6] --- blend into the buffer (src-over),
								// pack 0xAARRGGBB
								f32 src_a =
									cover * color.a * params.transparency;
								/* out = color * src_a + dst * (1.0f - src_a);
								 */
								Vec4F32 dst = Vec4F32FromPacked(*pixel);
								Vec4F32 out =
									Vec4F32Add(Vec4F32Scale(color, src_a),
											   Vec4F32Scale(dst, 1.0f - src_a));
								*pixel = PackedFromVec4F32(out);
							}
						}
					}

					batch = batch->next;
				}

				batchgroup_node = batchgroup_node->next;
			}
		} break;
		case R_PassKind_NULL:
		case R_PassKind_COUNT: {
		} break;
		}

		pass_node = pass_node->next;
	}

	OS_PresentPixels(sw_window->window, sw_window->pixels, sw_window->width,
					 sw_window->height);
}

root_function R_Pass *R_PassListPush(Arena *arena, R_PassList *list,
									R_PassKind pass_kind) {
	R_PassNode *node = PushStruct(arena, R_PassNode);
	R_Pass *pass = &node->v;

	pass->kind = pass_kind;
	switch (pass_kind) {
	case R_PassKind_UI: {
		pass->params_ui = PushStruct(arena, R_PassParams_UI);
	} break;
	case R_PassKind_COUNT:
	case R_PassKind_NULL: {
	} break;
	}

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

root_function void *R_BatchListPush(Arena *arena, R_BatchList *list,
								   u64 capacity, u64 instance_size) {
	R_Batch *batch = list->last;

	if (batch == NULL || batch->byte_count >= batch->byte_capacity) {
		void *try_new_instance =
			ArenaPush(arena, instance_size, AlignOf(instance_size));

		void *end_of_batch_block =
			batch ? batch->value + instance_size * batch->instance_capacity : 0;

		if (batch != NULL &&
			batch->instance_count == batch->instance_capacity &&
			try_new_instance == end_of_batch_block) {
			batch->instance_capacity += 1;
			batch->byte_capacity += instance_size;
		} else {
			ArenaPop(arena, instance_size);
			batch = PushStruct(arena, R_Batch);
			batch->instance_capacity = capacity;
			batch->byte_capacity = capacity * instance_size;
			batch->value =
				PushArrayNonZero(arena, u8, instance_size * capacity);
			batch->instance_count = 0;
			batch->byte_count = 0;

			if (list->instance_count == 0) {
				list->first = batch;
				list->last = batch;
			} else {
				list->last->next = batch;
				list->last = batch;
			}
			list->batch_count++;
		}
	}
	void *result = batch->value + batch->instance_count * instance_size;
	batch->instance_count++;
	list->instance_count++;
	batch->byte_count += instance_size;
	list->byte_count += instance_size;
	return result;
}
