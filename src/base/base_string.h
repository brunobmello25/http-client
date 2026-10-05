#ifndef BASE_STRING_H
#define BASE_STRING_H

#include <stdio.h>

#include "../base/base_arena.h"
#include "../base/base_core.h"

typedef struct {
	char *s;
	i32 length;
	i32 capacity;
} String;

String string_alloc_capacity(Arena *arena, i32 capacity);
String string_alloc(Arena *arena);
String string_append(Arena *arena, String left, String right);
String string_append_char(Arena *arena, String str, char c);
void string_to_cstr(String str, char *buf, i32 buflen);
String string_from_static(Arena *arena, const char *static_str);
void string_print(FILE *out, String string);

#endif
