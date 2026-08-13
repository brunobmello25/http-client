#include "draw_core.h"

D_CTX d_ctx = {}; // TODO: make this not global

D_Bucket *D_BucketMake(Arena *arena) {
	D_Bucket *bucket = PushStruct(arena, D_Bucket);
	bucket->rect_capacity = 256;
	bucket->rects = PushArray(arena, R_Rect2DInst, bucket->rect_capacity);
	bucket->rect_count = 0;
	return bucket;
}

void D_PushBucket(Arena *arena, D_Bucket *bucket) {
	d_ctx.active_arena = arena;
	d_ctx.active_bucket = bucket;
}

void D_PopBucket(void) { d_ctx.active_bucket = NULL; }

void D_Rect2D_(Rng2F32 rect, D_RectParams *params) {
	D_Bucket *bucket = d_ctx.active_bucket;
	Vec4F32 color = params->color;

	if (bucket && bucket->rect_count < bucket->rect_capacity) {
		if (d_ctx.clip_rect_top > 0) {
			// override rect to be only what intersects
			// with the current clipping context
			// TODO: currently we are baking clip values
			// directly on the draw result, and this means
			// that a rectangle that clips will be basically
			// a non uniform resize instead of an actual clip.
			// eventually, we should stop baking the clip information
			// from this spot and move it to somewhere else so that
			// it acurately discards clipped pixels
			rect = Rng2F32Intersect(rect, D_TopClipRect());
			// if intersection is invalid, skip drawing
			if (rect.x0 >= rect.x1 || rect.y0 >= rect.y1)
				return;
		}
		color.a *= D_TopTransparency();

		// get current rect instance
		R_Rect2DInst *inst = bucket->rects + bucket->rect_count++;

		inst->dst_rect = rect;
		inst->border_thickness = params->border_thickness;
		inst->softness = params->softness;
		for (Corner corner = Corner_00; corner < Corner_COUNT; corner++) {
			inst->colors[corner] = color; // TODO: support per-corner colors
			inst->corner_radii[corner] =
				params->corner_radius; // TODO: support per-corner radii
		}
	}
}

void D_BeginFrame(void) {
	d_ctx.clip_rect_top = 0;
	d_ctx.transparency_stack_top = 0;
}

void D_EndFrame(void) {}

void D_Submit(R_Handle equip, D_Bucket *bucket) {
	R_WindowSubmit(equip, bucket->rects, bucket->rect_count);
}

// ========================================================
// CLIP RECTS
// ========================================================

void D_PushClipRect(Rng2F32 rect) {
	Assert(d_ctx.clip_rect_top < D_MAX_CLIP_RECTS);
	d_ctx.clip_rects[d_ctx.clip_rect_top++] = rect;
}

void D_PopClipRect(void) {
	if (d_ctx.clip_rect_top > 0) {
		d_ctx.clip_rect_top--;
	}
}

Rng2F32 D_TopClipRect(void) {
	if (d_ctx.clip_rect_top == 0) {
		return R2F32P(-1e30f, -1e30f, 1e30f, 1e30f);
	}
	return d_ctx.clip_rects[d_ctx.clip_rect_top - 1];
}

// ========================================================
// TRANSPARENCY CONTEXT
// ========================================================

void D_PushTransparency(f32 transparency) {
	Assert(d_ctx.transparency_stack_top < D_MAX_TRANSPARENCY_STACK);
	d_ctx.transparency_stack[d_ctx.transparency_stack_top++] = transparency;
}

void D_PopTransparency(void) {
	if (d_ctx.transparency_stack_top > 0) {
		d_ctx.transparency_stack_top--;
	}
}

f32 D_TopTransparency(void) {
	if (d_ctx.transparency_stack_top == 0) {
		return 1.0f;
	}
	return d_ctx.transparency_stack[d_ctx.transparency_stack_top - 1];
}
