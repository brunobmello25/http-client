#ifndef OS_GFX_H
#define OS_GFX_H

#include "../base/base_arena.h"
#include "../base/base_core.h"
#include "../base/base_math.h"
#include "../base/base_string.h"
#include "os_core.h"

#include "generated/os_gfx.meta.h"

typedef u32 OS_Modifiers;
enum { // TODO: clang-format this
	OS_Modifier_Ctrl = (1 << 0),
	OS_Modifier_Shift = (1 << 1),
	OS_Modifier_Alt = (1 << 2),
};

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

root_function void OS_InitGfx(void);
root_function OS_Handle OS_WindowOpen(OS_WindowFlags flags, Vec2I64 size,
									 String8 title);
root_function void OS_WindowClose(OS_Handle handle);
root_function Rng2F32 OS_ClientRectFromWindow(OS_Handle handle);
root_function OS_EventList OS_GetEvents(Arena *arena);
root_function Vec2F32 OS_MouseFromWindow(OS_Handle handle);
root_function f32 OS_DPIFromWindow(OS_Handle handle);

root_function OS_CursorKind OS_CursorKindFromResizeSides(Side x, Side y);
root_function void OS_SetCursor(OS_CursorKind kind);

root_function String8 OS_StringFromKey(OS_Key key);

#endif
