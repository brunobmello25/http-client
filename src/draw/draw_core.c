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

	if (bucket && bucket->rect_count < bucket->rect_capacity) {
		R_Rect2DInst *inst = bucket->rects + bucket->rect_count++;
		inst->dst_rect = rect;
		inst->border_thickness = params->border_thickness;
		inst->softness = params->softness;
		for (Corner corner = Corner_00; corner < Corner_COUNT; corner++) {
			inst->colors[corner] =
				params->color; // TODO: support per-corner colors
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
	d_ctx.clip_rects[d_ctx.clip_rect_top++] = rect;
}

void D_PopClipRect(void) { d_ctx.clip_rect_top--; }

Rng2F32 D_TopClipRect(void) {
	return d_ctx.clip_rects[d_ctx.clip_rect_top - 1];
}
