#include "base_string.h"
#include "base_arena.h"
#include "base_core.h"

String string_from_lit(const char *lit) {
	String result = {0};
	result.is_static = TRUE;
	result.length = strlen(lit);
	result.capacity = result.length;
	result.data = (u8 *)lit;
	return result;
}

String string_from_cstr(Arena *arena, const char *lit) {

	String result = {0};
	result.is_static = FALSE;
	result.length = strlen(lit);
	result.capacity = result.length * 2;
	result.data = PushArray(arena, u8, result.capacity);
	MemoryCopy(result.data, lit, result.length);
	return result;
}

char *string_to_cstr(Arena *arena, String str) {
	char *result = PushArray(arena, char, str.length + 1);
	MemoryCopy(result, str.data, str.length);
	result[str.length] = '\0';
	return result;
}
