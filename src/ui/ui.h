#ifndef UI_H
#define UI_H

#include "base/base_core.h"
#include "base/base_string.h"

typedef enum UI_Axis2 {
	UI_AXIS2_X,
	UI_AXIS2_Y,
} UI_Axis2;

typedef enum UI_SizeKind {
	UI_SIZEKIND_PIXELS,
	UI_SIZEKIND_TEXT,
	UI_SIZEKIND_PERCENT,
	UI_SIZEKIND_GROW,
	UI_SIZEKIND_FIT,
} UI_SizeKind;

typedef struct {
	UI_SizeKind kind;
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

typedef struct UI_Box UI_Box;
struct UI_Box {
	UI_BoxFlags flags;

	UI_Box* parent;
	UI_Box* first;
	UI_Box* last;
	UI_Box* next;
	UI_Box* prev;
};

typedef struct {
	b32 clicked;
} UI_Comm;

#endif
