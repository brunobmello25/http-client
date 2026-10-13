#ifndef UI_H
#define UI_H

#include "../app/app.h"
#include "../base/base_arena.h"
#include "../base/base_string.h"
#include "clay.h"

typedef struct {
	Clay_ElementId id;
	Arena *frame_arena;
	String buffer;
	i32 font_size;
} UI_TextInputParams;

#define TextInput(...) TextInput_((UI_TextInputParams){__VA_ARGS__})
void TextInput_(UI_TextInputParams params);

#endif
