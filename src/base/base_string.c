#include "base_string.h"
#include "base_arena.h"
#include "base_core.h"

String string_from_len_and_cap(u8 *cstr, i32 len, i32 cap) {
	String result = {0};
	result.data = cstr;
	result.length = len;
	result.capacity = cap;
	result.is_static = true;
	return result;
}

String strlit(const char *lit) {
	String result = {0};
	result.is_static = true;
	result.length = strlen(lit);
	result.capacity = result.length;
	result.data = (u8 *)lit;
	return result;
}

String string_from_cstr(Arena *arena, const char *lit) {

	String result = {0};
	result.is_static = false;
	result.length = strlen(lit);
	result.capacity = result.length * 2;
	result.data = PushArray(arena, u8, result.capacity);
	MemoryCopy(result.data, lit, result.length);
	return result;
}

char* string_to_cstr(Arena* arena, String str) {
	char* cstr = PushArray(arena, char, str.length + 1);
	for(u64 i = 0; i < str.length; i++) {
		cstr[i] = str.data[i];
	}
	cstr[str.length] = '\0';
	return cstr;
}

String substring(String string, u64 start, u64 end) {
	String result = {0};
	Assert(end >= start);
	result.data = string.data + start;
	result.length = end - start;
	result.capacity = string.capacity - start;
	return result;
}
