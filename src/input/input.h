#ifndef INPUT_H
#define INPUT_H

#include "base/base_core.h"
#include "base/base_math.h"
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
	Key_A,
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


#endif
