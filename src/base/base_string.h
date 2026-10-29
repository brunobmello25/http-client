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
char *string_to_cstr(Arena *arena, String str);

#endif
