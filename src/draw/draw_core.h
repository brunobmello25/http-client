#ifndef DRAW_CORE_H
#define DRAW_CORE_H

#include "../base/base_arena.h"
#include "../base/base_core.h"
#include "../base/base_math.h"
#include "../base/base_string.h"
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

typedef struct D_StyledString D_StyledString;
struct D_StyledString {
	String8 string;
	Vec4F32 color;
	u128 font_hash;
	f32 font_size;
	f32 underline_thickness;
	f32 strikethrough_thickness;
};

typedef struct D_StyledStringNode D_StyledStringNode;
struct D_StyledStringNode {
	D_StyledStringNode *next;
	D_StyledString v;
};

typedef struct D_StyledStringList D_StyledStringList;
struct D_StyledStringList {
	D_StyledStringNode *first;
	D_StyledStringNode *last;
	u64 count;
};

typedef struct D_StyledRun D_StyledRun;
struct D_StyledRun {
	String8 string;
	Vec4F32 color;
	f32 underline_thickness;
	f32 strikethrough_thickness;
};

typedef struct D_StyledRunNode D_StyledRunNode;
struct D_StyledRunNode {
	D_StyledRunNode *next;
	D_StyledRun v;
};

typedef struct D_StyledRunList D_StyledRunList;
struct D_StyledRunList {
	D_StyledRunNode *first;
	D_StyledRunNode *last;
	u64 node_count;
	Vec2F32 dim;
};

extern D_CTX d_ctx; // TODO: figure out how to make this not global

root_function Arena *D_ActiveArena(void);

root_function void D_StyledRuns2D(Vec2F32 pos, D_StyledRunList *runs, f32 max_x);

root_function D_Bucket *D_BucketMake(Arena *arena);
root_function void D_PushBucket(Arena *arena, D_Bucket *bucket);
root_function void D_PopBucket(void);
#define D_BucketScope(arena, bucket)                                           \
	DeferLoop(D_PushBucket((arena), (bucket)), D_PopBucket())

root_function R_Rect2DInst *D_Rect2D_(Rng2F32 rect, D_RectParams *params);
#define D_Rect2D(rect, ...)                                                    \
	D_Rect2D_(rect, &(D_RectParams){.color = {{1, 1, 1, 1}}, __VA_ARGS__})

root_function void D_BeginFrame(void);
root_function void D_EndFrame(void);
root_function void D_Submit(R_Handle equip, D_Bucket *bucket);

#define D_Clip(v) DeferLoop(D_PushClip(v), D_PopClip())
#define D_Transparency(v) DeferLoop(D_PushTransparency(v), D_PopTransparency())

// ========================================================
// CLIP RECTS
// ========================================================
root_function Rng2F32 D_PushClip(Rng2F32 rect);
root_function Rng2F32 D_PopClip(void);
root_function Rng2F32 D_TopClip(void);

// ========================================================
// TRANSPARENCY CONTEXT
// ========================================================
root_function f32 D_PushTransparency(f32 transparency);
root_function f32 D_PopTransparency(void);
root_function f32 D_TopTransparency(void);

#endif
