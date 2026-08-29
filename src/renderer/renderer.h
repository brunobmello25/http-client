#ifndef RENDERER_H
#define RENDERER_H

#include "../base/base_arena.h"
#include "../base/base_core.h"
#include "../base/base_math.h"
#include "../os/os_core.h"

// TODO: should probably swap these u64s for usizes

typedef union R_Handle R_Handle;
union R_Handle {
	u64 u64[4];
};

typedef struct R_Rect2DInst R_Rect2DInst;
struct R_Rect2DInst {
	Rng2F32 dst_rect;
	Vec4F32 colors[Corner_COUNT];
	f32 corner_radii[Corner_COUNT];
	f32 softness;
	f32 border_thickness;
};

typedef struct R_Batch R_Batch;
struct R_Batch {
	R_Batch *next;
	u8 *value;
	u64 byte_count, byte_capacity, instance_count, instance_capacity;
};

typedef struct R_BatchList R_BatchList;
struct R_BatchList {
	R_Batch *first;
	R_Batch *last;
	u64 batch_count, instance_count, byte_count;
};

typedef struct R_BatchGroup2DParams R_BatchGroup2DParams;
struct R_BatchGroup2DParams {
	Rng2F32 clip;
	f32 transparency;
};

typedef struct R_BatchGroup2DNode R_BatchGroup2DNode;
struct R_BatchGroup2DNode {
	R_BatchGroup2DNode *next;
	R_BatchList batches;
	R_BatchGroup2DParams params;
};

typedef struct R_BatchGroup2DList R_BatchGroup2DList;
struct R_BatchGroup2DList {
	R_BatchGroup2DNode *first;
	R_BatchGroup2DNode *last;
	u64 count;
};

typedef enum R_PassKind {
	R_PassKind_NULL,
	R_PassKind_UI,
	R_PassKind_COUNT,
} R_PassKind;

typedef struct R_PassParams_UI R_PassParams_UI;
struct R_PassParams_UI {
	R_BatchGroup2DList rects;
};

typedef struct R_Pass R_Pass;
struct R_Pass {
	R_PassKind kind;
	union {
		void *params;
		R_PassParams_UI *params_ui;
	};
};

typedef struct R_PassNode R_PassNode;
struct R_PassNode {
	R_PassNode *next;
	R_Pass v;
};

typedef struct R_PassList R_PassList;
struct R_PassList {
	R_PassNode *first;
	R_PassNode *last;
	u64 count;
};

root_function R_Handle R_WindowEquip(OS_Handle window, i32 width, i32 height);
root_function void R_WindowUnequip(OS_Handle window, R_Handle equip);

root_function void R_BeginFrame(void);
root_function void R_EndFrame(void);

root_function R_Pass *R_PassListPush(Arena *arena, R_PassList *list,
									 R_PassKind pass_kind);
root_function void *R_BatchListPush(Arena *arena, R_BatchList *list,
									u64 capacity, u64 instance_size);
#define R_BatchListPushStruct(arena, list, capacity, type)                     \
	(type *)R_BatchListPush((arena), (list), (capacity), sizeof(type))

root_function void R_WindowStart(R_Handle equip, i32 width, i32 height);
root_function void R_WindowSubmit(R_Handle equip, R_PassList *passes);
root_function void R_WindowFinish(R_Handle equip);

#endif
