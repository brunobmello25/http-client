#ifndef BASE_STRING_H
#define BASE_STRING_H

#include "../base/base_arena.h"
#include "../base/base_core.h"

typedef struct {
	char *s;
	i32 length;
	i32 capacity;
} String;

String string_alloc(Arena *arena);
void string_push_char(Arena *arena, String *string, char c);

#endif
