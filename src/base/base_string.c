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
	if (new_capacity == 0) {
		new_capacity = 128;
	}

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

void string_insert_at(Arena *arena, String *string, i32 index, char c) {
	if (index >= 0 && index <= string->length) {
		if (string->length == string->capacity) {
			*string = string_grow(arena, *string, string->capacity * 2);
		}

		MemoryMove(string->s + index + 1, string->s + index,
				   string->length - index);

		string->s[index] = c;
		string->length += 1;
	}
}

void string_remove_at(String *string, i32 index) {
	if (index >= 0 && index < string->length) {
		MemoryMove(string->s + index, string->s + index + 1,
				   string->length - index - 1);
		string->length -= 1;
	}
}

String string_from_cstr(Arena *arena, const char *cstr) {
	String result = {0};
	result.length = (i32)strlen(cstr);
	result.capacity = result.length * 2;
	result.s = PushArray(arena, char, result.capacity);
	MemoryCopy(result.s, cstr, result.length);
	return result;
}
