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
void string_insert_at(Arena *arena, String *string, i32 index, char c);
void string_remove_at(String *string, i32 index);
String string_from_cstr(Arena *arena, const char *cstr);

#endif
