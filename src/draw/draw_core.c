#include "draw_core.h"

D_CTX d_ctx = {0}; // TODO: make this not global

root_function D_Bucket *D_BucketMake(Arena *arena) {
	D_Bucket *bucket = PushStruct(arena, D_Bucket);
	return bucket;
}

root_function void D_PushBucket(Arena *arena, D_Bucket *bucket) {
	d_ctx.active_arena = arena;
	d_ctx.active_bucket = bucket;
}

root_function void D_PopBucket(void) { d_ctx.active_bucket = NULL; }

R_Pass *D_PassFromBucket(Arena *arena, D_Bucket *bucket) {
	R_Pass *result;
	if (bucket->passes.last && bucket->passes.last->v.kind == R_PassKind_UI) {
		result = &bucket->passes.last->v;
	} else {
		result = R_PassListPush(arena, &bucket->passes, R_PassKind_UI);
	}
	return result;
}

root_function R_Rect2DInst *D_Rect2D_(Rng2F32 rect, D_RectParams *params) {
	D_Bucket *bucket = d_ctx.active_bucket;
	Arena *arena = d_ctx.active_arena;
	Vec4F32 color = params->color;

	R_Rect2DInst *inst = 0;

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
			batchgroup_node->params.clip = D_TopClip();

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

		inst = R_BatchListPushStruct(arena, &batchgroup_node->batches, 256,
									 R_Rect2DInst);
		inst->dst_rect = rect;
		inst->border_thickness = params->border_thickness;
		inst->softness = params->softness;
		for (Corner corner = Corner_00; corner < Corner_COUNT; corner++) {
			inst->colors[corner] = color; // TODO: support per-corner colors
			inst->corner_radii[corner] =
				params->corner_radius; // TODO: support per-corner radius
		}
	}

	return inst;
}

root_function void D_BeginFrame(void) {
	d_ctx.clip_rect_top = 0;
	d_ctx.transparency_stack_top = 0;
}

root_function void D_EndFrame(void) {}

root_function void D_Submit(R_Handle equip, D_Bucket *bucket) {
	R_WindowSubmit(equip, &bucket->passes);
}

// ========================================================
// CLIP RECTS
// ========================================================

root_function Rng2F32 D_PushClip(Rng2F32 rect) {
	Assert(d_ctx.clip_rect_top < D_MAX_CLIP_RECTS);

	Rng2F32 prev = d_ctx.clip_rects[d_ctx.clip_rect_top];

	d_ctx.clip_rects[d_ctx.clip_rect_top++] = rect;

	if (d_ctx.active_bucket) {
		d_ctx.active_bucket->current_stack_gen++;
	}

	return prev;
}

root_function Rng2F32 D_PopClip(void) {
	Rng2F32 prev = D_TopClip();

	if (d_ctx.clip_rect_top > 0) {
		d_ctx.clip_rect_top--;
	}
	if (d_ctx.active_bucket) {
		d_ctx.active_bucket->current_stack_gen++;
	}

	return prev;
}

root_function Rng2F32 D_TopClip(void) {
	if (d_ctx.clip_rect_top == 0) {
		return R2F32P(-1e30f, -1e30f, 1e30f, 1e30f);
	}
	return d_ctx.clip_rects[d_ctx.clip_rect_top - 1];
}

// ========================================================
// TRANSPARENCY CONTEXT
// ========================================================

root_function f32 D_PushTransparency(f32 transparency) {
	Assert(d_ctx.transparency_stack_top < D_MAX_TRANSPARENCY_STACK);

	f32 prev = D_TopTransparency();

	d_ctx.transparency_stack[d_ctx.transparency_stack_top++] = transparency;
	if (d_ctx.active_bucket) {
		d_ctx.active_bucket->current_stack_gen++;
	}

	return prev;
}

root_function f32 D_PopTransparency(void) {
	f32 top = D_TopTransparency();

	if (d_ctx.transparency_stack_top > 0) {
		d_ctx.transparency_stack_top--;
	}
	if (d_ctx.active_bucket) {
		d_ctx.active_bucket->current_stack_gen++;
	}

	return top;
}

root_function f32 D_TopTransparency(void) {
	if (d_ctx.transparency_stack_top == 0) {
		return 1.0f;
	}
	return d_ctx.transparency_stack[d_ctx.transparency_stack_top - 1];
}

root_function Arena *D_ActiveArena(void) { return d_ctx.active_arena; }

root_function void D_StyledRuns2D(Vec2F32 pos, D_StyledRunList *runs, f32 max_x) {
	// TODO: stub: walk runs but don't push any rects yet
	// real implementation will iterate pieces and call D_Rect2D per glyph
}
