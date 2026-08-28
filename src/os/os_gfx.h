#ifndef OS_GFX_H
#define OS_GFX_H

#include "../base/base_arena.h"
#include "../base/base_core.h"
#include "../base/base_math.h"
#include "../base/base_string.h"
#include "os_core.h"

typedef u32 OS_Modifiers;
enum { // TODO: clang-format this
	OS_Modifier_Ctrl = (1 << 0),
	OS_Modifier_Shift = (1 << 1),
	OS_Modifier_Alt = (1 << 2),
};

typedef enum OS_Key {
	OS_Key_Null,
	OS_Key_Esc,
	OS_Key_F1,
	OS_Key_F2,
	OS_Key_F3,
	OS_Key_F4,
	OS_Key_F5,
	OS_Key_F6,
	OS_Key_F7,
	OS_Key_F8,
	OS_Key_F9,
	OS_Key_F10,
	OS_Key_F11,
	OS_Key_F12,
	OS_Key_F13,
	OS_Key_F14,
	OS_Key_F15,
	OS_Key_F16,
	OS_Key_F17,
	OS_Key_F18,
	OS_Key_F19,
	OS_Key_F20,
	OS_Key_F21,
	OS_Key_F22,
	OS_Key_F23,
	OS_Key_F24,
	OS_Key_GraveAccent,
	OS_Key_0,
	OS_Key_1,
	OS_Key_2,
	OS_Key_3,
	OS_Key_4,
	OS_Key_5,
	OS_Key_6,
	OS_Key_7,
	OS_Key_8,
	OS_Key_9,
	OS_Key_Minus,
	OS_Key_Equal,
	OS_Key_Backspace,
	OS_Key_Delete,
	OS_Key_Tab,
	OS_Key_A,
	OS_Key_B,
	OS_Key_C,
	OS_Key_D,
	OS_Key_E,
	OS_Key_F,
	OS_Key_G,
	OS_Key_H,
	OS_Key_I,
	OS_Key_J,
	OS_Key_K,
	OS_Key_L,
	OS_Key_M,
	OS_Key_N,
	OS_Key_O,
	OS_Key_P,
	OS_Key_Q,
	OS_Key_R,
	OS_Key_S,
	OS_Key_T,
	OS_Key_U,
	OS_Key_V,
	OS_Key_W,
	OS_Key_X,
	OS_Key_Y,
	OS_Key_Z,
	OS_Key_Space,
	OS_Key_Enter,
	OS_Key_Ctrl,
	OS_Key_Shift,
	OS_Key_Alt,
	OS_Key_Up,
	OS_Key_Left,
	OS_Key_Down,
	OS_Key_Right,
	OS_Key_PageUp,
	OS_Key_PageDown,
	OS_Key_Home,
	OS_Key_End,
	OS_Key_ForwardSlash,
	OS_Key_Period,
	OS_Key_Comma,
	OS_Key_Quote,
	OS_Key_LeftBracket,
	OS_Key_RightBracket,
	OS_Key_Insert,
	OS_Key_MouseLeft,
	OS_Key_MouseMiddle,
	OS_Key_MouseRight,
	OS_Key_Semicolon,
	OS_Key_COUNT,
} OS_Key;

typedef enum OS_EventKind OS_EventKind;
enum OS_EventKind {
	OS_EventKind_Null,
	OS_EventKind_WindowClose,
	OS_EventKind_WindowLoseFocus,
	OS_EventKind_Press,
	OS_EventKind_Release,
	OS_EventKind_Text,
	OS_EventKind_Scroll,
	OS_EventKind_DropFile,
	OS_EventKind_COUNT,
};

typedef u32 OS_WindowFlags;
enum {
	OS_WindowFlag_CustomBorder = (1 << 0),
};

typedef struct OS_Event OS_Event;
struct OS_Event {
	OS_Event *next;
	OS_Event *prev;
	OS_Handle window;
	OS_EventKind kind;
	OS_Modifiers modifiers;
	OS_Key key;
	u32 character;
	Vec2F32 position;
	Vec2F32 scroll;
	String8 path;
};

typedef struct OS_EventList OS_EventList;
struct OS_EventList {
	OS_Event *first;
	OS_Event *last;
	u64 count;
};

typedef enum OS_CursorKind {
	OS_CursorKind_Null,
	OS_CursorKind_Hidden,
	OS_CursorKind_Pointer,
	OS_CursorKind_Hand,
	OS_CursorKind_WestEast,
	OS_CursorKind_NorthSouth,
	OS_CursorKind_NorthEastSouthWest,
	OS_CursorKind_NorthWestSouthEast,
	OS_CursorKind_AllCardinalDirections,
	OS_CursorKind_IBar,
	OS_CursorKind_Blocked,
	OS_CursorKind_Loading,
	OS_CursorKind_Pan,
	OS_CursorKind_COUNT,
} OS_CursorKind;

void OS_InitGfx(void);
OS_Handle OS_WindowOpen(OS_WindowFlags flags, Vec2I64 size, String8 title);
void OS_WindowClose(OS_Handle handle);
Rng2F32 OS_ClientRectFromWindow(OS_Handle handle);
OS_EventList OS_GetEvents(Arena *arena);
Vec2F32 OS_MouseFromWindow(OS_Handle handle);
f32 OS_DPIFromWindow(OS_Handle handle);

OS_CursorKind OS_CursorKindFromResizeSides(Side x, Side y);
void OS_SetCursor(OS_CursorKind kind);

#endif
