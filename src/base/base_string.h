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

String strlit(const char *lit);
String string_from_len_and_cap(u8 *cstr, i32 len, i32 cap);
String substring(String string, u64 start, u64 end);
String string_from_cstr(Arena *arena, const char *lit);
char* string_to_cstr(Arena* arena, String str);

#endif
