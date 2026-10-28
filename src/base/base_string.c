#include "base_string.h"
#include "base_arena.h"
#include "base_core.h"

String string_alloc_capacity(Arena *arena, i32 capacity) {
	String str = {0};
	str.capacity = capacity;
	str.s = PushArray(arena, char, str.capacity);
	return str;
}

String string_alloc(Arena *arena) { return string_alloc_capacity(arena, 128); }

String string_grow(Arena *arena, String string, i32 new_capacity) {
	if (new_capacity <= string.capacity)
		return string;

	char *new_s = PushArray(arena, char, new_capacity);
	for (i32 i = 0; i < string.length; i += 1) {
		new_s[i] = string.s[i];
	}

	string.capacity = new_capacity;
	string.s = new_s;
	return string;
}

void string_push_char(Arena *arena, String *string, char c) {
	if (string->length == string->capacity) {
		*string = string_grow(arena, *string, string->capacity * 2);
	}

	string->s[string->length] = c;
	string->length += 1;
}
