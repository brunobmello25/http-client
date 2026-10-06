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

// TODO(consistency): these functions are inconsistent.
// Part of the return a new string, part of them modify in place
String string_alloc_capacity(Arena *arena, i32 capacity);
String string_alloc(Arena *arena);
String string_concat(Arena *arena, String left, String right);
String string_grow(Arena *arena, String string, i32 new_cap);
String string_concat_char(Arena *arena, String str, char c);
void string_to_cstr(String str, char *buf, i32 buflen);
String string_from_static(Arena *arena, const char *static_str);
void string_print(FILE *out, String string);
void string_append_cstr(Arena *arena, String *string, char *cstr);

#endif
