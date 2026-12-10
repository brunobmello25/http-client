#ifndef APP_H
#define APP_H

#include "base/base_math.h"
#include "base/base_arena.h"
#include "render/render.h"

#define FONT_ID_BODY_REGULAR 0
typedef enum {
	FontID_BodyRegular,
} FontID;

typedef enum {
	MouseBtn_Left,
	MouseBtn_Right,
	MouseBtn_COUNT,
} MouseBtn;

typedef struct {
	b32 pressed, down, released;
	b32 repeated;
} ButtonState;

typedef enum {
	Key_Backspace,
	Key_Delete,
	Key_Enter,
	Key_Tab,
	Key_Escape,
	Key_Left,
	Key_Right,
	Key_Up,
	Key_Down,
	Key_Home,
	Key_End,
	Key_COUNT,
} Key;

typedef struct {
	b32 shift;
	b32 Ctrl;
	b32 Alt;
} KeyMods;

#define INPUT_TEXT_MAX 32
typedef struct {
	Vec2 mouse_pos;
	ButtonState mouse[MouseBtn_COUNT];
	Vec2 scroll;

	ButtonState keys[Key_COUNT];
	KeyMods mods;

	u32 text[INPUT_TEXT_MAX];
	i32 text_count;
} AppInput;

typedef struct {
	b32 is_initialized;
	i32 window_width, window_height;
	AppInput input;

	Arena* permanent_arena;

	Arena* render_arena;
	RenderState* render;
} AppState;

#define APP_LOOP(name) \
	void name(AppState* state)
typedef APP_LOOP(app_loop_fn);
extern APP_LOOP(app_loop);

#endif
