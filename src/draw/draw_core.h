#ifndef DRAW_CORE_H
#define DRAW_CORE_H

#include "../base/base_arena.h"
#include "../base/base_core.h"
#include "../base/base_math.h"
#include "../renderer/renderer.h"

#define D_MAX_CLIP_RECTS 16
#define D_MAX_TRANSPARENCY_STACK 16

typedef struct D_Bucket D_Bucket;
struct D_Bucket {
	R_PassList passes;
	u64 current_stack_gen;
	u64 last_cmd_stack_gen;
};

typedef struct D_RectParams D_RectParams;
struct D_RectParams {
	Vec4F32 color;
	union {
		f32 corner_radius;
		f32 radius;
		f32 corner;
		f32 r;
	};
	union {
		f32 border_thickness;
		f32 border;
		f32 thickness;
		f32 t;
	};
	union {
		f32 softness;
		f32 soft;
		f32 s;
	};
};

typedef struct D_CTX D_CTX;
struct D_CTX {
	D_Bucket *active_bucket;
	Arena *active_arena;

	Rng2F32 clip_rects[D_MAX_CLIP_RECTS];
	i32 clip_rect_top;

	f32 transparency_stack[D_MAX_TRANSPARENCY_STACK];
	i32 transparency_stack_top;
};

extern D_CTX d_ctx; // TODO: figure out how to make this not global

D_Bucket *D_BucketMake(Arena *arena);
void D_PushBucket(Arena *arena, D_Bucket *bucket);
void D_PopBucket(void);
#define D_BucketScope(arena, bucket)                                           \
	DeferLoop(D_PushBucket((arena), (bucket)), D_PopBucket())

void D_Rect2D_(Rng2F32 rect, D_RectParams *params);
#define D_Rect2D(rect, ...)                                                    \
	D_Rect2D_(rect, &(D_RectParams){.color = {{1, 1, 1, 1}}, __VA_ARGS__})

void D_BeginFrame(void);
void D_EndFrame(void);
void D_Submit(R_Handle equip, D_Bucket *bucket);

// ========================================================
// CLIP RECTS
// ========================================================
void D_PushClipRect(Rng2F32 rect);
void D_PopClipRect(void);
Rng2F32 D_TopClipRect(void);

// ========================================================
// TRANSPARENCY CONTEXT
// ========================================================
void D_PushTransparency(f32 transparency);
void D_PopTransparency(void);
f32 D_TopTransparency(void);

#endif
