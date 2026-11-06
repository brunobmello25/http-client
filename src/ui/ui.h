#ifndef UI_H
#define UI_H

#include "base/base_arena.h"
#include "base/base_core.h"
#include "base/base_string.h"

// TODO: decide if i want to abstract raylib out of this ui layer and have our own data structures
#include <raylib.h>

typedef enum UI_Axis2 {
	UI_Axis2_X,
	UI_Axis2_Y,
	UI_Axis2_COUNT,
} UI_Axis2;

typedef enum UI_SizeKind {
	UI_SizeKind_Pixels,
	UI_SizeKind_Text,
	UI_SizeKind_Percent,
	UI_SizeKind_Grow,
	UI_SizeKind_Fit,
} UI_SizeKind;

typedef struct {
	UI_SizeKind kind;
	f32 magnitude;
} UI_Size;

typedef u32 UI_BoxFlags;
enum {
	UI_BoxFlag_Clickable           = ( 1 << 0 ),
	UI_BoxFlag_DrawBackground      = ( 1 << 1 ),
	UI_BoxFlag_DrawBorder          = ( 1 << 2 ),
	UI_BoxFlag_DrawText            = ( 1 << 3 ),
	UI_BoxFlag_Clip                = ( 1 << 4 ),
	UI_BoxFlag_ScrollX             = ( 1 << 5 ),
	UI_BoxFlag_ScrollY             = ( 1 << 6 ),
	UI_BoxFlag_HotAnimation        = ( 1 << 7 ),
	UI_BoxFlag_ActiveAnimation     = ( 1 << 8 ),
	UI_BoxFlag_TextInput           = ( 1 << 9 ),
	UI_BoxFlag_KeyboardFocusable   = ( 1 << 10),
};

typedef enum UI_Align {
	UI_Align_Start,
	UI_Align_Center,
	UI_Align_End,
	UI_Align_Stretch,
} UI_Align;

typedef struct UI_BoxState UI_BoxState;
struct UI_BoxState {
	u64 last_frame_index;
	u64 id_hash;
	UI_BoxState* next_in_hash_table;
};

typedef struct UI_Box UI_Box;
struct UI_Box {
	UI_BoxFlags flags;

	UI_Box* parent;
	UI_Box* first;
	UI_Box* next;

	// TODO: better id handling later
	const char* id;
	UI_BoxState* state;

	char* text;

	UI_Size size[UI_Axis2_COUNT];
	UI_Axis2 child_axis;
	UI_Align align;
	f32 child_gap;

	Rectangle computed_rect;
	Rectangle clip_rect;
	Rectangle inner_rect;
	f32 intrinsic[UI_Axis2_COUNT];
	f32 padding;
	f32 border_thickness;
	Color border_color;
};

typedef struct {
	b32 clicked;
} UI_Comm;

// TODO: MAYBE make this generic. not sure
typedef struct UI_BoxStackNode UI_BoxStackNode;
struct UI_BoxStackNode {
	UI_Box* e;
	UI_BoxStackNode* next;
};

typedef struct {
	UI_Box* root;
	u64 frame_index;

	Arena* permanent_arena;
	Arena* build_arenas[2];
	Arena* arena;

	f32 window_width;
	f32 window_height;

	UI_BoxStackNode* parent_stack;

	UI_BoxState* box_state_hash_table[1024];
} UI;

UI* UI_Init(Arena* permanent_arena);
void UI_BeginFrame(UI* ui);
void UI_EndFrame();
void UI_PushParent(UI_Box* parent);
void UI_PopParent();
UI_BoxState* UI_BoxStateGet(const char* id);

typedef struct {
	UI_BoxFlags flags;
	UI_Size size[UI_Axis2_COUNT];
	Color border_color;
	Color background_color;
	String text;
	f32 padding;
	f32 child_gap;
	UI_Axis2 child_axis;
	UI_Align align;
	f32 border_thickness;
} UI_BoxMakeParams;
UI_Box* UI_BoxMake_(const char* id, UI_BoxMakeParams params);
#define UI_BoxMake(id, ...) UI_BoxMake_(id, (UI_BoxMakeParams){__VA_ARGS__})

#define UI_Grow(mag) ((UI_Size){.kind = UI_SizeKind_Grow,   .magnitude = mag})
#define UI_Px(px)   ((UI_Size){.kind = UI_SizeKind_Pixels, .magnitude = px})
#define UI_Percentage(percentage) ((UI_Size){.kind = UI_SizeKind_Percent, .magnitude = percentage})
#define UI_Text() ((UI_Size){ .kind = UI_SizeKind_Text })
#define UI_Fit() ((UI_Size){ .kind = UI_SizeKind_Fit })

#endif
