#ifndef UI_H
#define UI_H

#include "clay.h"

#include "../base/base_arena.h"
#include "../base/base_string.h"

typedef struct {
	Clay_String id;
	b32 *selected;
	String buffer;
	Arena *frame_arena;
} UI_TextInputParams;

#define TextInput(...) TextInput_((UI_TextInputParams){ __VA_ARGS__ });
void TextInput_(UI_TextInputParams params);

#endif
