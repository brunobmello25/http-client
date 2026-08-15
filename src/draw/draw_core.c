#include "draw_core.h"

D_CTX d_ctx = {}; // TODO: make this not global

D_Bucket *D_BucketMake(Arena *arena) {
	D_Bucket *bucket = PushStruct(arena, D_Bucket);
	return bucket;
}

void D_PushBucket(Arena *arena, D_Bucket *bucket) {
	d_ctx.active_arena = arena;
	d_ctx.active_bucket = bucket;
}

void D_PopBucket(void) { d_ctx.active_bucket = NULL; }

internal_fn R_Pass *D_PassFromBucket(Arena *arena, D_Bucket *bucket) {
	R_Pass *result;
	if (bucket->passes.last && bucket->passes.last->v.kind == R_PassKind_UI) {
		result = &bucket->passes.last->v;
	} else {
		result = R_PassListPush(arena, &bucket->passes, R_PassKind_UI);
	}
	return result;
}

void D_Rect2D_(Rng2F32 rect, D_RectParams *params) {
	D_Bucket *bucket = d_ctx.active_bucket;
	Arena *arena = d_ctx.active_arena;
	Vec4F32 color = params->color;

	if (bucket) {
		R_Pass *pass = D_PassFromBucket(arena, bucket);

		R_BatchGroup2DNode *batchgroup_node = pass->params_ui->rects.last;
		// if there isnt a group yet or the stack counter changed (someone
		// pushed a clip rect or a transparency)
		if (batchgroup_node == NULL ||
			bucket->current_stack_gen != bucket->last_cmd_stack_gen) {
			// open a new group
			batchgroup_node = PushStruct(arena, R_BatchGroup2DNode);
			batchgroup_node->params.transparency = D_TopTransparency();
			batchgroup_node->params.clip = D_TopClipRect();

			if (pass->params_ui->rects.first == NULL) {
				pass->params_ui->rects.first = batchgroup_node;
				pass->params_ui->rects.last = batchgroup_node;
			} else {
				pass->params_ui->rects.last->next = batchgroup_node;
				pass->params_ui->rects.last = batchgroup_node;
			}
			pass->params_ui->rects.count++;

			bucket->last_cmd_stack_gen = bucket->current_stack_gen;
		}

		R_Rect2DInst *inst = R_BatchListPushStruct(
			arena, &batchgroup_node->batches, 256, R_Rect2DInst);
		inst->dst_rect = rect;
		inst->border_thickness = params->border_thickness;
		inst->softness = params->softness;
		for (Corner corner = Corner_00; corner < Corner_COUNT; corner++) {
			inst->colors[corner] = color; // TODO: support per-corner colors
			inst->corner_radii[corner] =
				params->corner_radius; // TODO: support per-corner radius
		}
	}
}

void D_BeginFrame(void) {
	d_ctx.clip_rect_top = 0;
	d_ctx.transparency_stack_top = 0;
}

void D_EndFrame(void) {}

void D_Submit(R_Handle equip, D_Bucket *bucket) {
	R_WindowSubmit(equip, &bucket->passes);
}

// ========================================================
// CLIP RECTS
// ========================================================

void D_PushClipRect(Rng2F32 rect) {
	Assert(d_ctx.clip_rect_top < D_MAX_CLIP_RECTS);
	d_ctx.clip_rects[d_ctx.clip_rect_top++] = rect;
	if (d_ctx.active_bucket) {
		d_ctx.active_bucket->current_stack_gen++;
	}
}

void D_PopClipRect(void) {
	if (d_ctx.clip_rect_top > 0) {
		d_ctx.clip_rect_top--;
	}
	if (d_ctx.active_bucket) {
		d_ctx.active_bucket->current_stack_gen++;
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
	if (d_ctx.active_bucket) {
		d_ctx.active_bucket->current_stack_gen++;
	}
}

void D_PopTransparency(void) {
	if (d_ctx.transparency_stack_top > 0) {
		d_ctx.transparency_stack_top--;
	}
	if (d_ctx.active_bucket) {
		d_ctx.active_bucket->current_stack_gen++;
	}
}

f32 D_TopTransparency(void) {
	if (d_ctx.transparency_stack_top == 0) {
		return 1.0f;
	}
	return d_ctx.transparency_stack[d_ctx.transparency_stack_top - 1];
}
