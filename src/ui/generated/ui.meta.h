#ifndef GENERATED_UI_META_H
#define GENERATED_UI_META_H

typedef enum UI_IconKind
{
UI_IconKind_Null,
UI_IconKind_Check,
UI_IconKind_FilledCircle,
UI_IconKind_FilledStar,
UI_IconKind_HollowStar,
UI_IconKind_Plus,
UI_IconKind_Pencil,
UI_IconKind_TrashCan,
UI_IconKind_ClosedFolder,
UI_IconKind_OpenFolder,
UI_IconKind_FilePlain,
UI_IconKind_FileCopy,
UI_IconKind_FileTxt,
UI_IconKind_FileImg,
UI_IconKind_FileSound,
UI_IconKind_FileArchive,
UI_IconKind_Gears,
UI_IconKind_Sound0,
UI_IconKind_Sound1,
UI_IconKind_Sound2,
UI_IconKind_DownTri,
UI_IconKind_UpTri,
UI_IconKind_LeftTri,
UI_IconKind_RightTri,
UI_IconKind_LeftCaret,
UI_IconKind_RightCaret,
UI_IconKind_UpCaret,
UI_IconKind_DownCaret,
UI_IconKind_Refresh,
UI_IconKind_Undo,
UI_IconKind_Redo,
UI_IconKind_Machine,
UI_IconKind_X,
UI_IconKind_Maximize,
UI_IconKind_Restore,
UI_IconKind_Minimize,
UI_IconKind_Lock,
UI_IconKind_Unlock,
UI_IconKind_Tag,
UI_IconKind_Save,
UI_IconKind_Gamepad,
UI_IconKind_Keyboard,
UI_IconKind_UnfilledCheck,
UI_IconKind_FilledCheck,
UI_IconKind_Warning,
UI_IconKind_Question,
UI_IconKind_Info,
UI_IconKind_Eye,
UI_IconKind_EyeCovered,
UI_IconKind_COUNT,
}
UI_IconKind;

typedef struct UI_SeedKeyNode UI_SeedKeyNode; struct UI_SeedKeyNode{UI_SeedKeyNode *next; UI_Key v;};
typedef struct UI_ParentNode UI_ParentNode; struct UI_ParentNode{UI_ParentNode *next; UI_Box * v;};
typedef struct UI_FlagsNode UI_FlagsNode; struct UI_FlagsNode{UI_FlagsNode *next; UI_BoxFlags v;};
typedef struct UI_HoverCursorNode UI_HoverCursorNode; struct UI_HoverCursorNode{UI_HoverCursorNode *next; OS_CursorKind v;};
typedef struct UI_FocusHotNode UI_FocusHotNode; struct UI_FocusHotNode{UI_FocusHotNode *next; UI_FocusKind v;};
typedef struct UI_FocusActiveNode UI_FocusActiveNode; struct UI_FocusActiveNode{UI_FocusActiveNode *next; UI_FocusKind v;};
typedef struct UI_ChildLayoutAxisNode UI_ChildLayoutAxisNode; struct UI_ChildLayoutAxisNode{UI_ChildLayoutAxisNode *next; Axis2 v;};
typedef struct UI_FixedXNode UI_FixedXNode; struct UI_FixedXNode{UI_FixedXNode *next; f32 v;};
typedef struct UI_FixedYNode UI_FixedYNode; struct UI_FixedYNode{UI_FixedYNode *next; f32 v;};
typedef struct UI_PrefWidthNode UI_PrefWidthNode; struct UI_PrefWidthNode{UI_PrefWidthNode *next; UI_Size v;};
typedef struct UI_PrefHeightNode UI_PrefHeightNode; struct UI_PrefHeightNode{UI_PrefHeightNode *next; UI_Size v;};
typedef struct UI_OpacityNode UI_OpacityNode; struct UI_OpacityNode{UI_OpacityNode *next; f32 v;};
typedef struct UI_TextColorNode UI_TextColorNode; struct UI_TextColorNode{UI_TextColorNode *next; Vec4F32 v;};
typedef struct UI_BackgroundColorNode UI_BackgroundColorNode; struct UI_BackgroundColorNode{UI_BackgroundColorNode *next; Vec4F32 v;};
typedef struct UI_BorderColorNode UI_BorderColorNode; struct UI_BorderColorNode{UI_BorderColorNode *next; Vec4F32 v;};
typedef struct UI_OverlayColorNode UI_OverlayColorNode; struct UI_OverlayColorNode{UI_OverlayColorNode *next; Vec4F32 v;};
typedef struct UI_FillColorNode UI_FillColorNode; struct UI_FillColorNode{UI_FillColorNode *next; Vec4F32 v;};
typedef struct UI_CursorColorNode UI_CursorColorNode; struct UI_CursorColorNode{UI_CursorColorNode *next; Vec4F32 v;};
typedef struct UI_CornerRadius00Node UI_CornerRadius00Node; struct UI_CornerRadius00Node{UI_CornerRadius00Node *next; f32 v;};
typedef struct UI_CornerRadius01Node UI_CornerRadius01Node; struct UI_CornerRadius01Node{UI_CornerRadius01Node *next; f32 v;};
typedef struct UI_CornerRadius10Node UI_CornerRadius10Node; struct UI_CornerRadius10Node{UI_CornerRadius10Node *next; f32 v;};
typedef struct UI_CornerRadius11Node UI_CornerRadius11Node; struct UI_CornerRadius11Node{UI_CornerRadius11Node *next; f32 v;};
typedef struct UI_BorderThicknessNode UI_BorderThicknessNode; struct UI_BorderThicknessNode{UI_BorderThicknessNode *next; f32 v;};
typedef struct UI_FontNode UI_FontNode; struct UI_FontNode{UI_FontNode *next; u128 v;};
typedef struct UI_FontSizeNode UI_FontSizeNode; struct UI_FontSizeNode{UI_FontSizeNode *next; f32 v;};
typedef struct UI_TextAlignNode UI_TextAlignNode; struct UI_TextAlignNode{UI_TextAlignNode *next; UI_TextAlignment v;};
typedef struct UI_TextEdgePaddingNode UI_TextEdgePaddingNode; struct UI_TextEdgePaddingNode{UI_TextEdgePaddingNode *next; f32 v;};
#define UI_DeclStackNils \
struct\
{\
UI_SeedKeyNode seed_key_nil_stack_top;\
UI_ParentNode parent_nil_stack_top;\
UI_FlagsNode flags_nil_stack_top;\
UI_HoverCursorNode hover_cursor_nil_stack_top;\
UI_FocusHotNode focus_hot_nil_stack_top;\
UI_FocusActiveNode focus_active_nil_stack_top;\
UI_ChildLayoutAxisNode child_layout_axis_nil_stack_top;\
UI_FixedXNode fixed_x_nil_stack_top;\
UI_FixedYNode fixed_y_nil_stack_top;\
UI_PrefWidthNode pref_width_nil_stack_top;\
UI_PrefHeightNode pref_height_nil_stack_top;\
UI_OpacityNode opacity_nil_stack_top;\
UI_TextColorNode text_color_nil_stack_top;\
UI_BackgroundColorNode background_color_nil_stack_top;\
UI_BorderColorNode border_color_nil_stack_top;\
UI_OverlayColorNode overlay_color_nil_stack_top;\
UI_FillColorNode fill_color_nil_stack_top;\
UI_CursorColorNode cursor_color_nil_stack_top;\
UI_CornerRadius00Node corner_radius_00_nil_stack_top;\
UI_CornerRadius01Node corner_radius_01_nil_stack_top;\
UI_CornerRadius10Node corner_radius_10_nil_stack_top;\
UI_CornerRadius11Node corner_radius_11_nil_stack_top;\
UI_BorderThicknessNode border_thickness_nil_stack_top;\
UI_FontNode font_nil_stack_top;\
UI_FontSizeNode font_size_nil_stack_top;\
UI_TextAlignNode text_align_nil_stack_top;\
UI_TextEdgePaddingNode text_edge_padding_nil_stack_top;\
}
#define UI_InitStackNils(state) \
state->seed_key_nil_stack_top.v = UI_KeyZero();\
state->parent_nil_stack_top.v = &ui_g_nil_box;\
state->flags_nil_stack_top.v = 0;\
state->hover_cursor_nil_stack_top.v = OS_CursorKind_Null;\
state->focus_hot_nil_stack_top.v = UI_FocusKind_Null;\
state->focus_active_nil_stack_top.v = UI_FocusKind_Null;\
state->child_layout_axis_nil_stack_top.v = Axis2_X;\
state->fixed_x_nil_stack_top.v = 0;\
state->fixed_y_nil_stack_top.v = 0;\
state->pref_width_nil_stack_top.v = UI_Pixels(200.f, 1.f);\
state->pref_height_nil_stack_top.v = UI_Pixels(2.f, 1.f);\
state->opacity_nil_stack_top.v = 1.f;\
state->text_color_nil_stack_top.v = V4F32(1, 1, 1, 1);\
state->background_color_nil_stack_top.v = V4F32(0.3f, 0.3f, 0.3f, 0.8f);\
state->border_color_nil_stack_top.v = V4F32(1, 1, 1, 0.3f);\
state->overlay_color_nil_stack_top.v = V4F32(0, 0, 0, 0);\
state->fill_color_nil_stack_top.v = V4F32(0.3f, 0.7f, 0.9f, 0.4f);\
state->cursor_color_nil_stack_top.v = V4F32(0.4f, 0.9f, 0.3f, 0.8f);\
state->corner_radius_00_nil_stack_top.v = 0;\
state->corner_radius_01_nil_stack_top.v = 0;\
state->corner_radius_10_nil_stack_top.v = 0;\
state->corner_radius_11_nil_stack_top.v = 0;\
state->border_thickness_nil_stack_top.v = 1;\
state->font_nil_stack_top.v = ui_g_mono_font_hash;\
state->font_size_nil_stack_top.v = 16.f;\
state->text_align_nil_stack_top.v = UI_TextAlignment_Left;\
state->text_edge_padding_nil_stack_top.v = 0.f;\

#define UI_DeclStacks \
struct\
{\
struct { UI_SeedKeyNode *top; UI_SeedKeyNode *free; b32 auto_pop; } seed_key_stack;\
struct { UI_ParentNode *top; UI_ParentNode *free; b32 auto_pop; } parent_stack;\
struct { UI_FlagsNode *top; UI_FlagsNode *free; b32 auto_pop; } flags_stack;\
struct { UI_HoverCursorNode *top; UI_HoverCursorNode *free; b32 auto_pop; } hover_cursor_stack;\
struct { UI_FocusHotNode *top; UI_FocusHotNode *free; b32 auto_pop; } focus_hot_stack;\
struct { UI_FocusActiveNode *top; UI_FocusActiveNode *free; b32 auto_pop; } focus_active_stack;\
struct { UI_ChildLayoutAxisNode *top; UI_ChildLayoutAxisNode *free; b32 auto_pop; } child_layout_axis_stack;\
struct { UI_FixedXNode *top; UI_FixedXNode *free; b32 auto_pop; } fixed_x_stack;\
struct { UI_FixedYNode *top; UI_FixedYNode *free; b32 auto_pop; } fixed_y_stack;\
struct { UI_PrefWidthNode *top; UI_PrefWidthNode *free; b32 auto_pop; } pref_width_stack;\
struct { UI_PrefHeightNode *top; UI_PrefHeightNode *free; b32 auto_pop; } pref_height_stack;\
struct { UI_OpacityNode *top; UI_OpacityNode *free; b32 auto_pop; } opacity_stack;\
struct { UI_TextColorNode *top; UI_TextColorNode *free; b32 auto_pop; } text_color_stack;\
struct { UI_BackgroundColorNode *top; UI_BackgroundColorNode *free; b32 auto_pop; } background_color_stack;\
struct { UI_BorderColorNode *top; UI_BorderColorNode *free; b32 auto_pop; } border_color_stack;\
struct { UI_OverlayColorNode *top; UI_OverlayColorNode *free; b32 auto_pop; } overlay_color_stack;\
struct { UI_FillColorNode *top; UI_FillColorNode *free; b32 auto_pop; } fill_color_stack;\
struct { UI_CursorColorNode *top; UI_CursorColorNode *free; b32 auto_pop; } cursor_color_stack;\
struct { UI_CornerRadius00Node *top; UI_CornerRadius00Node *free; b32 auto_pop; } corner_radius_00_stack;\
struct { UI_CornerRadius01Node *top; UI_CornerRadius01Node *free; b32 auto_pop; } corner_radius_01_stack;\
struct { UI_CornerRadius10Node *top; UI_CornerRadius10Node *free; b32 auto_pop; } corner_radius_10_stack;\
struct { UI_CornerRadius11Node *top; UI_CornerRadius11Node *free; b32 auto_pop; } corner_radius_11_stack;\
struct { UI_BorderThicknessNode *top; UI_BorderThicknessNode *free; b32 auto_pop; } border_thickness_stack;\
struct { UI_FontNode *top; UI_FontNode *free; b32 auto_pop; } font_stack;\
struct { UI_FontSizeNode *top; UI_FontSizeNode *free; b32 auto_pop; } font_size_stack;\
struct { UI_TextAlignNode *top; UI_TextAlignNode *free; b32 auto_pop; } text_align_stack;\
struct { UI_TextEdgePaddingNode *top; UI_TextEdgePaddingNode *free; b32 auto_pop; } text_edge_padding_stack;\
}
#define UI_InitStacks(state) \
state->seed_key_stack.top = &state->seed_key_nil_stack_top; state->seed_key_stack.free = 0; state->seed_key_stack.auto_pop = 0;\
state->parent_stack.top = &state->parent_nil_stack_top; state->parent_stack.free = 0; state->parent_stack.auto_pop = 0;\
state->flags_stack.top = &state->flags_nil_stack_top; state->flags_stack.free = 0; state->flags_stack.auto_pop = 0;\
state->hover_cursor_stack.top = &state->hover_cursor_nil_stack_top; state->hover_cursor_stack.free = 0; state->hover_cursor_stack.auto_pop = 0;\
state->focus_hot_stack.top = &state->focus_hot_nil_stack_top; state->focus_hot_stack.free = 0; state->focus_hot_stack.auto_pop = 0;\
state->focus_active_stack.top = &state->focus_active_nil_stack_top; state->focus_active_stack.free = 0; state->focus_active_stack.auto_pop = 0;\
state->child_layout_axis_stack.top = &state->child_layout_axis_nil_stack_top; state->child_layout_axis_stack.free = 0; state->child_layout_axis_stack.auto_pop = 0;\
state->fixed_x_stack.top = &state->fixed_x_nil_stack_top; state->fixed_x_stack.free = 0; state->fixed_x_stack.auto_pop = 0;\
state->fixed_y_stack.top = &state->fixed_y_nil_stack_top; state->fixed_y_stack.free = 0; state->fixed_y_stack.auto_pop = 0;\
state->pref_width_stack.top = &state->pref_width_nil_stack_top; state->pref_width_stack.free = 0; state->pref_width_stack.auto_pop = 0;\
state->pref_height_stack.top = &state->pref_height_nil_stack_top; state->pref_height_stack.free = 0; state->pref_height_stack.auto_pop = 0;\
state->opacity_stack.top = &state->opacity_nil_stack_top; state->opacity_stack.free = 0; state->opacity_stack.auto_pop = 0;\
state->text_color_stack.top = &state->text_color_nil_stack_top; state->text_color_stack.free = 0; state->text_color_stack.auto_pop = 0;\
state->background_color_stack.top = &state->background_color_nil_stack_top; state->background_color_stack.free = 0; state->background_color_stack.auto_pop = 0;\
state->border_color_stack.top = &state->border_color_nil_stack_top; state->border_color_stack.free = 0; state->border_color_stack.auto_pop = 0;\
state->overlay_color_stack.top = &state->overlay_color_nil_stack_top; state->overlay_color_stack.free = 0; state->overlay_color_stack.auto_pop = 0;\
state->fill_color_stack.top = &state->fill_color_nil_stack_top; state->fill_color_stack.free = 0; state->fill_color_stack.auto_pop = 0;\
state->cursor_color_stack.top = &state->cursor_color_nil_stack_top; state->cursor_color_stack.free = 0; state->cursor_color_stack.auto_pop = 0;\
state->corner_radius_00_stack.top = &state->corner_radius_00_nil_stack_top; state->corner_radius_00_stack.free = 0; state->corner_radius_00_stack.auto_pop = 0;\
state->corner_radius_01_stack.top = &state->corner_radius_01_nil_stack_top; state->corner_radius_01_stack.free = 0; state->corner_radius_01_stack.auto_pop = 0;\
state->corner_radius_10_stack.top = &state->corner_radius_10_nil_stack_top; state->corner_radius_10_stack.free = 0; state->corner_radius_10_stack.auto_pop = 0;\
state->corner_radius_11_stack.top = &state->corner_radius_11_nil_stack_top; state->corner_radius_11_stack.free = 0; state->corner_radius_11_stack.auto_pop = 0;\
state->border_thickness_stack.top = &state->border_thickness_nil_stack_top; state->border_thickness_stack.free = 0; state->border_thickness_stack.auto_pop = 0;\
state->font_stack.top = &state->font_nil_stack_top; state->font_stack.free = 0; state->font_stack.auto_pop = 0;\
state->font_size_stack.top = &state->font_size_nil_stack_top; state->font_size_stack.free = 0; state->font_size_stack.auto_pop = 0;\
state->text_align_stack.top = &state->text_align_nil_stack_top; state->text_align_stack.free = 0; state->text_align_stack.auto_pop = 0;\
state->text_edge_padding_stack.top = &state->text_edge_padding_nil_stack_top; state->text_edge_padding_stack.free = 0; state->text_edge_padding_stack.auto_pop = 0;\

#define UI_AutoPopStacks(state) \
if(state->seed_key_stack.auto_pop) { UI_PopSeedKey(); state->seed_key_stack.auto_pop = 0; }\
if(state->parent_stack.auto_pop) { UI_PopParent(); state->parent_stack.auto_pop = 0; }\
if(state->flags_stack.auto_pop) { UI_PopFlags(); state->flags_stack.auto_pop = 0; }\
if(state->hover_cursor_stack.auto_pop) { UI_PopHoverCursor(); state->hover_cursor_stack.auto_pop = 0; }\
if(state->focus_hot_stack.auto_pop) { UI_PopFocusHot(); state->focus_hot_stack.auto_pop = 0; }\
if(state->focus_active_stack.auto_pop) { UI_PopFocusActive(); state->focus_active_stack.auto_pop = 0; }\
if(state->child_layout_axis_stack.auto_pop) { UI_PopChildLayoutAxis(); state->child_layout_axis_stack.auto_pop = 0; }\
if(state->fixed_x_stack.auto_pop) { UI_PopFixedX(); state->fixed_x_stack.auto_pop = 0; }\
if(state->fixed_y_stack.auto_pop) { UI_PopFixedY(); state->fixed_y_stack.auto_pop = 0; }\
if(state->pref_width_stack.auto_pop) { UI_PopPrefWidth(); state->pref_width_stack.auto_pop = 0; }\
if(state->pref_height_stack.auto_pop) { UI_PopPrefHeight(); state->pref_height_stack.auto_pop = 0; }\
if(state->opacity_stack.auto_pop) { UI_PopOpacity(); state->opacity_stack.auto_pop = 0; }\
if(state->text_color_stack.auto_pop) { UI_PopTextColor(); state->text_color_stack.auto_pop = 0; }\
if(state->background_color_stack.auto_pop) { UI_PopBackgroundColor(); state->background_color_stack.auto_pop = 0; }\
if(state->border_color_stack.auto_pop) { UI_PopBorderColor(); state->border_color_stack.auto_pop = 0; }\
if(state->overlay_color_stack.auto_pop) { UI_PopOverlayColor(); state->overlay_color_stack.auto_pop = 0; }\
if(state->fill_color_stack.auto_pop) { UI_PopFillColor(); state->fill_color_stack.auto_pop = 0; }\
if(state->cursor_color_stack.auto_pop) { UI_PopCursorColor(); state->cursor_color_stack.auto_pop = 0; }\
if(state->corner_radius_00_stack.auto_pop) { UI_PopCornerRadius00(); state->corner_radius_00_stack.auto_pop = 0; }\
if(state->corner_radius_01_stack.auto_pop) { UI_PopCornerRadius01(); state->corner_radius_01_stack.auto_pop = 0; }\
if(state->corner_radius_10_stack.auto_pop) { UI_PopCornerRadius10(); state->corner_radius_10_stack.auto_pop = 0; }\
if(state->corner_radius_11_stack.auto_pop) { UI_PopCornerRadius11(); state->corner_radius_11_stack.auto_pop = 0; }\
if(state->border_thickness_stack.auto_pop) { UI_PopBorderThickness(); state->border_thickness_stack.auto_pop = 0; }\
if(state->font_stack.auto_pop) { UI_PopFont(); state->font_stack.auto_pop = 0; }\
if(state->font_size_stack.auto_pop) { UI_PopFontSize(); state->font_size_stack.auto_pop = 0; }\
if(state->text_align_stack.auto_pop) { UI_PopTextAlign(); state->text_align_stack.auto_pop = 0; }\
if(state->text_edge_padding_stack.auto_pop) { UI_PopTextEdgePadding(); state->text_edge_padding_stack.auto_pop = 0; }\

root_function UI_Key                UI_TopSeedKey(void);
root_function UI_Box *              UI_TopParent(void);
root_function UI_BoxFlags           UI_TopFlags(void);
root_function OS_CursorKind         UI_TopHoverCursor(void);
root_function UI_FocusKind          UI_TopFocusHot(void);
root_function UI_FocusKind          UI_TopFocusActive(void);
root_function Axis2                 UI_TopChildLayoutAxis(void);
root_function f32                   UI_TopFixedX(void);
root_function f32                   UI_TopFixedY(void);
root_function UI_Size               UI_TopPrefWidth(void);
root_function UI_Size               UI_TopPrefHeight(void);
root_function f32                   UI_TopOpacity(void);
root_function Vec4F32               UI_TopTextColor(void);
root_function Vec4F32               UI_TopBackgroundColor(void);
root_function Vec4F32               UI_TopBorderColor(void);
root_function Vec4F32               UI_TopOverlayColor(void);
root_function Vec4F32               UI_TopFillColor(void);
root_function Vec4F32               UI_TopCursorColor(void);
root_function f32                   UI_TopCornerRadius00(void);
root_function f32                   UI_TopCornerRadius01(void);
root_function f32                   UI_TopCornerRadius10(void);
root_function f32                   UI_TopCornerRadius11(void);
root_function f32                   UI_TopBorderThickness(void);
root_function u128                  UI_TopFont(void);
root_function f32                   UI_TopFontSize(void);
root_function UI_TextAlignment      UI_TopTextAlign(void);
root_function f32                   UI_TopTextEdgePadding(void);
root_function UI_Key                UI_PushSeedKey(UI_Key v);
root_function UI_Box *              UI_PushParent(UI_Box * v);
root_function UI_BoxFlags           UI_PushFlags(UI_BoxFlags v);
root_function OS_CursorKind         UI_PushHoverCursor(OS_CursorKind v);
root_function UI_FocusKind          UI_PushFocusHot(UI_FocusKind v);
root_function UI_FocusKind          UI_PushFocusActive(UI_FocusKind v);
root_function Axis2                 UI_PushChildLayoutAxis(Axis2 v);
root_function f32                   UI_PushFixedX(f32 v);
root_function f32                   UI_PushFixedY(f32 v);
root_function UI_Size               UI_PushPrefWidth(UI_Size v);
root_function UI_Size               UI_PushPrefHeight(UI_Size v);
root_function f32                   UI_PushOpacity(f32 v);
root_function Vec4F32               UI_PushTextColor(Vec4F32 v);
root_function Vec4F32               UI_PushBackgroundColor(Vec4F32 v);
root_function Vec4F32               UI_PushBorderColor(Vec4F32 v);
root_function Vec4F32               UI_PushOverlayColor(Vec4F32 v);
root_function Vec4F32               UI_PushFillColor(Vec4F32 v);
root_function Vec4F32               UI_PushCursorColor(Vec4F32 v);
root_function f32                   UI_PushCornerRadius00(f32 v);
root_function f32                   UI_PushCornerRadius01(f32 v);
root_function f32                   UI_PushCornerRadius10(f32 v);
root_function f32                   UI_PushCornerRadius11(f32 v);
root_function f32                   UI_PushBorderThickness(f32 v);
root_function u128                  UI_PushFont(u128 v);
root_function f32                   UI_PushFontSize(f32 v);
root_function UI_TextAlignment      UI_PushTextAlign(UI_TextAlignment v);
root_function f32                   UI_PushTextEdgePadding(f32 v);
root_function UI_Key                UI_PopSeedKey(void);
root_function UI_Box *              UI_PopParent(void);
root_function UI_BoxFlags           UI_PopFlags(void);
root_function OS_CursorKind         UI_PopHoverCursor(void);
root_function UI_FocusKind          UI_PopFocusHot(void);
root_function UI_FocusKind          UI_PopFocusActive(void);
root_function Axis2                 UI_PopChildLayoutAxis(void);
root_function f32                   UI_PopFixedX(void);
root_function f32                   UI_PopFixedY(void);
root_function UI_Size               UI_PopPrefWidth(void);
root_function UI_Size               UI_PopPrefHeight(void);
root_function f32                   UI_PopOpacity(void);
root_function Vec4F32               UI_PopTextColor(void);
root_function Vec4F32               UI_PopBackgroundColor(void);
root_function Vec4F32               UI_PopBorderColor(void);
root_function Vec4F32               UI_PopOverlayColor(void);
root_function Vec4F32               UI_PopFillColor(void);
root_function Vec4F32               UI_PopCursorColor(void);
root_function f32                   UI_PopCornerRadius00(void);
root_function f32                   UI_PopCornerRadius01(void);
root_function f32                   UI_PopCornerRadius10(void);
root_function f32                   UI_PopCornerRadius11(void);
root_function f32                   UI_PopBorderThickness(void);
root_function u128                  UI_PopFont(void);
root_function f32                   UI_PopFontSize(void);
root_function UI_TextAlignment      UI_PopTextAlign(void);
root_function f32                   UI_PopTextEdgePadding(void);
root_function UI_Key                UI_SetNextSeedKey(UI_Key v);
root_function UI_Box *              UI_SetNextParent(UI_Box * v);
root_function UI_BoxFlags           UI_SetNextFlags(UI_BoxFlags v);
root_function OS_CursorKind         UI_SetNextHoverCursor(OS_CursorKind v);
root_function UI_FocusKind          UI_SetNextFocusHot(UI_FocusKind v);
root_function UI_FocusKind          UI_SetNextFocusActive(UI_FocusKind v);
root_function Axis2                 UI_SetNextChildLayoutAxis(Axis2 v);
root_function f32                   UI_SetNextFixedX(f32 v);
root_function f32                   UI_SetNextFixedY(f32 v);
root_function UI_Size               UI_SetNextPrefWidth(UI_Size v);
root_function UI_Size               UI_SetNextPrefHeight(UI_Size v);
root_function f32                   UI_SetNextOpacity(f32 v);
root_function Vec4F32               UI_SetNextTextColor(Vec4F32 v);
root_function Vec4F32               UI_SetNextBackgroundColor(Vec4F32 v);
root_function Vec4F32               UI_SetNextBorderColor(Vec4F32 v);
root_function Vec4F32               UI_SetNextOverlayColor(Vec4F32 v);
root_function Vec4F32               UI_SetNextFillColor(Vec4F32 v);
root_function Vec4F32               UI_SetNextCursorColor(Vec4F32 v);
root_function f32                   UI_SetNextCornerRadius00(f32 v);
root_function f32                   UI_SetNextCornerRadius01(f32 v);
root_function f32                   UI_SetNextCornerRadius10(f32 v);
root_function f32                   UI_SetNextCornerRadius11(f32 v);
root_function f32                   UI_SetNextBorderThickness(f32 v);
root_function u128                  UI_SetNextFont(u128 v);
root_function f32                   UI_SetNextFontSize(f32 v);
root_function UI_TextAlignment      UI_SetNextTextAlign(UI_TextAlignment v);
root_function f32                   UI_SetNextTextEdgePadding(f32 v);
root_global String8 ui_g_icon_kind_string_table[49];


#endif // GENERATED_UI_META_H
