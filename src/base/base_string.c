#include "base_string.h"
#include "base_arena.h"
#include "base_core.h"

#include <stdio.h>
#include <string.h>

String string_alloc_capacity(Arena *arena, i32 capacity) {
	String str = { 0 };
	str.capacity = capacity;
	str.s = PushArray(arena, char, str.capacity);
	return str;
}

String string_alloc(Arena *arena) {
	return string_alloc_capacity(arena, 128);
}

String string_concat(Arena *arena, String left, String right) {
	String new = string_alloc_capacity(arena, left.capacity + right.capacity);

	for (i32 char_i = 0; char_i < left.length; char_i += 1) {
		new.s[char_i] = left.s[char_i];
	}
	for (i32 char_i = 0; char_i < right.length; char_i += 1) {
		new.s[char_i] = right.s[char_i];
	}

	return new;
}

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

void string_append_cstr(Arena *arena, String *string, char *cstr) {
	i32 cstrlen = strlen(cstr);

	if (string->length + cstrlen > string->capacity) {
		*string = string_grow(arena, *string, string->capacity * 2 + cstrlen);
	}

	for (i32 i = 0; i < cstrlen; i += 1) {
		string->s[i + string->length] = cstr[i];
	}

	string->length += cstrlen;
}

String string_concat_char(Arena *arena, String str, char c) {
	if (str.length == str.capacity) {
		str = string_alloc_capacity(arena, str.capacity * 2);
	}

	str.s[str.length] = c;
	str.length += 1;
	return str;
}

void string_to_cstr(String str, char *buf, i32 buflen) {
	i32 last = Clamp(str.length, 0, buflen - 1);
	for (i32 i = 0; i < str.length && i < buflen; i += 1) {
		buf[i] = str.s[i];
	}
	buf[last] = '\0';
}

String string_from_static(Arena *arena, const char *static_str) {
	i32 length = strlen(static_str);

	String result = string_alloc_capacity(arena, length * 2);
	result.length = length;
	for (i32 i = 0; i < length; i += 1) {
		result.s[i] = static_str[i];
	}
	return result;
}

void string_print(FILE *out, String string) {
	// TODO(perf): improve this print. instead of fprintf each char, print all at once
	for (i32 i = 0; i < string.length; i += 1) {
		fprintf(out, "%c", string.s[i]);
	}
	fprintf(out, "\n");
}
