#ifndef BASE_STRING_H
#define BASE_STRING_H

#include "base_arena.h"
#include "base_core.h"

typedef struct {
	u8 *data;
	u64 length;
	u64 capacity;
	b32 is_static;
} String;

String string_from_lit(const char *lit);
String string_from_cstr(Arena *arena, const char *lit);
char *cstr_from_chars_and_len(Arena *arena, char* chars, u64 len);
char *cstr_from_codepoints(Arena* arena, const i32* codepoints, u64 length);

#endif
