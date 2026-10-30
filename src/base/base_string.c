#include "base_string.h"
#include "base_arena.h"
#include "base_core.h"
#include "raylib.h"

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

char *cstr_from_chars_and_len(Arena *arena, char* chars, u64 len) {
	char *result = PushArray(arena, char, len + 1);
	MemoryCopy(result, chars, len);
	result[len] = '\0';
	return result;
}

char *cstr_from_codepoints(Arena* arena, const i32* codepoints, u64 length) {
	char *result = PushArray(arena, char, length * 4 + 1);

	u64 n = 0;
	for(u64 i = 0; i < length; i++) {
		i32 size = 0;
		const char *bytes = CodepointToUTF8(codepoints[i], &size);
		MemoryCopy(result + n, bytes, size);
		n += size;
	}
	result[n] = '\0';
	return result;
}
