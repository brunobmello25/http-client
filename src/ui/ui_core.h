#ifndef UI_CORE_H
#define UI_CORE_H

#include "../base/base_arena.h"
#include "../base/base_core.h"
#include "../base/base_math.h"
#include "../os/os_gfx.h"

typedef u128 UI_Key;

typedef enum UI_FocusKind {
	UI_FocusKind_Null,
	UI_FocusKind_Passive,
	UI_FocusKind_Active,
} UI_FocusKind;

typedef enum UI_SizeKind {
	UI_SizeKind_Pixels,
	UI_SizeKind_TextContent,
	UI_SizeKind_PercentageOfParent,
	UI_SizeKind_ChildrenSum,
	UI_SizeKind_LargestChild,
} UI_SizeKind;

typedef struct UI_Size {
	UI_SizeKind kind;
	f32 value;
	f32 natural;
} UI_Size;

typedef enum UI_TextAlignment {
	UI_TextAlignment_Left,
	UI_TextAlignment_Center,
	UI_TextAlignment_Right,
} UI_TextAlignment;

typedef enum UI_BoxFlag { // TODO: clang-format
	UI_BoxFlag_Clickable = (1 << 0),
	UI_BoxFlag_Hoverable = (1 << 1),
	UI_BoxFlag_Scrollable = (1 << 2),
	UI_BoxFlag_Drawable = (1 << 3),
	UI_BoxFlag_AnchorLeft = (1 << 4),
	UI_BoxFlag_AnchorRight = (1 << 5),
	UI_BoxFlag_AnchorTop = (1 << 6),
	UI_BoxFlag_AnchorBottom = (1 << 7),
	UI_BoxFlag_Clip = (1 << 8),
	UI_BoxFlag_DrawBackground = (1 << 9),
	UI_BoxFlag_DrawBorder = (1 << 10),
	UI_BoxFlag_DrawDropShadow = (1 << 11),
	UI_BoxFlag_DrawHotEffects = (1 << 12),
	UI_BoxFlag_DrawActiveEffects = (1 << 13),
	UI_BoxFlag_Disabled = (1 << 14),
} UI_BoxFlag;
typedef u32 UI_BoxFlags;

//- box

typedef struct UI_Box UI_Box;
struct UI_Box {
	// tree links
	UI_Box *first;
	UI_Box *last;
	UI_Box *next;
	UI_Box *prev;
	UI_Box *parent;
	u64 child_count;

	// key
	UI_Key key;

	// per-frame parameters (from stacks)
	UI_BoxFlags flags;
	UI_Size pref_size[Axis2_COUNT];
	Axis2 child_layout_axis;
	OS_CursorKind hover_cursor;
	f32 opacity;

	// post layout data
	Vec2F32 calc_size;
	Vec2F32 calc_rel_pos;
	Rng2F32 rect;

	// persistent cross-frame state
	f32 hot_t;
	f32 active_t;
	f32 disabled_t;

	// styling TODO: inline, change to extensions?
	Vec4F32 background_color;
	Vec4F32 border_color;
	f32 corner_radii[Corner_COUNT];
	f32 border_thickness;
};

typedef struct UI_BoxRec UI_BoxRec;
struct UI_BoxRec {
	UI_Box *next;
	i32 push_count;
	i32 pop_count;
};

typedef enum UI_SignalFlag { // TODO: clang format
	UI_SignalFlag_LeftPressed = (1 << 0),
	UI_SignalFlag_LeftReleased = (1 << 1),
	UI_SignalFlag_RightPressed = (1 << 2),
	UI_SignalFlag_RightReleased = (1 << 3),
	UI_SignalFlag_Hovering = (1 << 4),
	UI_SignalFlag_Scrolling = (1 << 5),
	UI_SignalFlag_DropHovering = (1 << 6),
	UI_SignalFlag_Drop = (1 << 7),
} UI_SignalFlag;
typedef u32 UI_SignalFlags;

typedef struct UI_Signal {
	UI_SignalFlags flags;
	Vec2F32 delta;
	Vec2F32 wall_delta;
	f32 scroll;
	UI_Box *hovered_box;
} UI_Signal;

#define UI_Pixels(v, n) ((UI_Size){UI_SizeKind_Pixels, (v), (n)})

#include "generated/ui.meta.h"

typedef struct UI_BoxSlot {
	UI_Box *first;
	UI_Box *last;
	u64 count;
} UI_BoxSlot;

typedef struct UI_State {
	Arena *frame_arenas[2];
	Arena *build_arenas[2];
	Arena *arena;
	u64 build_gen;
	UI_Box *root;
	UI_BoxSlot hot;
	UI_BoxSlot active;
	UI_DeclStackNils;
	UI_DeclStacks;
} UI_State;

//- globals

global UI_Box ui_g_nil_box;

//- function declarations

root_function UI_Key UI_KeyZero(void);
root_function b32 UI_KeyMatch(UI_Key a, UI_Key b);
root_function UI_Key UI_KeyFromString(String8 str);

root_function Arena *UI_BuildArena(void);
root_function Arena *UI_PushArena(void);

root_function void UI_BeginFrame(Vec2I64 root_dim);
root_function void UI_EndFrame(void);

root_function void UI_BeginBuild(Arena *arena, Vec2I64 root_dim);
root_function void UI_EndBuild(void);

root_function UI_Box *UI_BoxMake(UI_Key key, UI_BoxFlags flags);
root_function b32 UI_BoxIsNil(UI_Box *box);

root_function UI_Signal UI_SignalFromBox(UI_Box *box);

root_function void UI_PushCornerRadius(f32 v);
root_function void UI_PopCornerRadius(void);
root_function void UI_PushPrefSize(Axis2 axis, UI_Size v);
root_function void UI_PopPrefSize(Axis2 axis);

root_function UI_Box *UI_Root(void);
root_function UI_BoxRec UI_BoxRecurseDepthFirst(UI_Box *box, UI_Box *stopper,
												MemberOffset sib,
												MemberOffset child);
#define UI_BoxRecurseDepthFirstPost(box, stopper)                              \
	UI_BoxRecurseDepthFirst((box), (stopper), MemberOff(UI_Box, prev),         \
							MemberOff(UI_Box, last))

root_function void UI_BoxEquipStyle(UI_Box *box, Vec4F32 bg_color,
									Vec4F32 border_color, f32 corner_radius,
									f32 border_thickness);
root_function void UI_LayoutRoot(UI_Box *root, Axis2 axis);

root_function UI_State *UI_StateAlloc(void);
root_function void UI_SelectState(UI_State *state);
root_function UI_State *UI_SelectedState(void);
root_function void UI_StateRelease(UI_State *state);

//- defer macros

#define UI_Parent(v) DeferLoop(UI_PushParent(v), UI_PopParent())
#define UI_Flags(v) DeferLoop(UI_PushFlags(v), UI_PopFlags())
#define UI_HoverCursor(v) DeferLoop(UI_PushHoverCursor(v), UI_PopHoverCursor())
#define UI_FocusHot(v) DeferLoop(UI_PushFocusHot(v), UI_PopFocusHot())
#define UI_FocusActive(v) DeferLoop(UI_PushFocusActive(v), UI_PopFocusActive())
#define UI_ChildLayoutAxis(v)                                                  \
	DeferLoop(UI_PushChildLayoutAxis(v), UI_PopChildLayoutAxis())
#define UI_FixedX(v) DeferLoop(UI_PushFixedX(v), UI_PopFixedX())
#define UI_FixedY(v) DeferLoop(UI_PushFixedY(v), UI_PopFixedY())
#define UI_Opacity(v) DeferLoop(UI_PushOpacity(v), UI_PopOpacity())
#define UI_TextColor(v) DeferLoop(UI_PushTextColor(v), UI_PopTextColor())
#define UI_BackgroundColor(v)                                                  \
	DeferLoop(UI_PushBackgroundColor(v), UI_PopBackgroundColor())
#define UI_BorderColor(v) DeferLoop(UI_PushBorderColor(v), UI_PopBorderColor())
#define UI_OverlayColor(v)                                                     \
	DeferLoop(UI_PushOverlayColor(v), UI_PopOverlayColor())
#define UI_FillColor(v) DeferLoop(UI_PushFillColor(v), UI_PopFillColor())
#define UI_CursorColor(v) DeferLoop(UI_PushCursorColor(v), UI_PopCursorColor())
#define UI_CornerRadius00(v)                                                   \
	DeferLoop(UI_PushCornerRadius00(v), UI_PopCornerRadius00())
#define UI_CornerRadius01(v)                                                   \
	DeferLoop(UI_PushCornerRadius01(v), UI_PopCornerRadius01())
#define UI_CornerRadius10(v)                                                   \
	DeferLoop(UI_PushCornerRadius10(v), UI_PopCornerRadius10())
#define UI_CornerRadius11(v)                                                   \
	DeferLoop(UI_PushCornerRadius11(v), UI_PopCornerRadius11())
#define UI_BorderThickness(v)                                                  \
	DeferLoop(UI_PushBorderThickness(v), UI_PopBorderThickness())
#define UI_Font(v) DeferLoop(UI_PushFont(v), UI_PopFont())
#define UI_FontSize(v) DeferLoop(UI_PushFontSize(v), UI_PopFontSize())
#define UI_TextAlign(v) DeferLoop(UI_PushTextAlign(v), UI_PopTextAlign())
#define UI_TextEdgePadding(v)                                                  \
	DeferLoop(UI_PushTextEdgePadding(v), UI_PopTextEdgePadding())
#define UI_PrefSize(axis, v)                                                   \
	DeferLoop(UI_PushPrefSize(axis, v), UI_PopPrefSize(axis))

#endif
