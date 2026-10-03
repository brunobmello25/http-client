#include "base_string.h"
#include "base_core.h"

String string_alloc_capacity(Arena *arena, i32 capacity) {
	String str = { 0 };
	str.capacity = capacity;
	str.s = PushArray(arena, char, str.capacity);
	return str;
}

String string_alloc(Arena *arena) {
	return string_alloc_capacity(arena, 128);
}

String string_append(Arena *arena, String left, String right) {
	String new = string_alloc_capacity(arena, left.capacity + right.capacity);

	for (i32 char_i = 0; char_i < left.length; char_i += 1) {
		new.s[char_i] = left.s[char_i];
	}
	for (i32 char_i = 0; char_i < right.length; char_i += 1) {
		new.s[char_i] = right.s[char_i];
	}

	return new;
}

String string_append_char(Arena *arena, String str, char c) {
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
