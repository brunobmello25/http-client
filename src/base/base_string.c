#include "base_string.h"
#include "base_arena.h"
#include "base_math.h"

// basic constructors
b32 CharIsSpace(u8 ch) {
	return ch == ' ' || ch == '\r' || ch == '\t' || ch == '\f' || ch == '\v' ||
		   ch == '\n';
}

u8 CharToLower(u8 ch) {
	return (ch >= 'A' && ch <= 'Z') ? ('a' + (ch - 'A')) : (ch);
}

u8 CharToForwardSlash(u8 ch) { return (ch == '\\' ? '/' : ch); }

u64 CalculateCStringLength(char *cstr) {
	u64 length = 0;
	for (; cstr[length]; length += 1) {
	}
	return length;
}

String8 Str8(u8 *str, u64 size) {
	String8 string;
	string.size = size;
	string.str = str;
	return string;
}

// substrings
String8 Substr8(String8 string, Rng1U64 rng) {
	u64 min = rng.min;
	u64 max = rng.max;
	if (max > string.size) {
		max = string.size;
	}
	if (min > string.size) {
		min = string.size;
	}
	if (min > max) {
		u64 swap = min;
		min = max;
		max = swap;
	}
	string.size = max - min;
	string.str += min;
	return string;
}

String8 Str8Skip(String8 string, u64 min) {
	return Substr8(string, R1U64(min, string.size));
}

String8 Str8Chop(String8 string, u64 nmax) {
	return Substr8(string, R1U64(0, string.size - nmax));
}

String8 Prefix8(String8 string, u64 size) {
	return Substr8(string, R1U64(0, size));
}

String8 Suffix8(String8 string, u64 size) {
	return Substr8(string, R1U64(string.size - size, string.size));
}

// matching
b32 Str8Match(String8 a, String8 b, MatchFlags flags) {
	b32 result = 0;
	if (a.size == b.size || flags & MatchFlag_RightSideSloppy) {
		result = 1;
		for (u64 i = 0; i < a.size; i += 1) {
			b32 match = (a.str[i] == b.str[i]);

			if (flags & MatchFlag_CaseInsensitive) {
				match |= (CharToLower(a.str[i]) == CharToLower(b.str[i]));
			}

			if (flags & MatchFlag_SlashInsensitive) {
				match |= (CharToForwardSlash(a.str[i]) ==
						  CharToForwardSlash(b.str[i]));
			}
			if (match == 0) {
				result = 0;
				break;
			}
		}
	}
	return result;
}

// skip/chop helpers
String8 Str8SkipWhitespace(String8 string) {
	u64 first_non_ws = 0;
	while (first_non_ws < string.size &&
		   CharIsSpace(string.str[first_non_ws])) {
		first_non_ws += 1;
	}

	return Substr8(string, R1U64(first_non_ws, string.size));
}

String8 Str8ChopWhitespace(String8 str) {
	u64 first_ws_at_end = str.size;
	for (u64 idx = str.size - 1; idx < str.size; idx -= 1) {
		if (!CharIsSpace(str.str[idx])) {
			break;
		}
		first_ws_at_end = idx;
	}
	return Substr8(str, R1U64(0, first_ws_at_end));
}

String8 Str8SkipChopWhitespace(String8 string) {
	return Str8SkipWhitespace(Str8ChopWhitespace(string));
}

// string lists
void Str8ListPushNode(String8List *list, String8Node *n) {
	if (list->node_count == 0) {
		list->first = list->last = n;
	} else {
		list->last->next = n;
		list->last = n;
	}
	list->node_count += 1;
	list->total_size += n->string.size;
}

void Str8ListPush(Arena *arena, String8List *list, String8 string) {
	String8Node *node = PushStruct(arena, String8Node);
	node->string = string;

	Str8ListPushNode(list, node);
}

void Str8ListConcatInPlace(String8List *list, String8List *to_push) {
	if (to_push->node_count == 0) {
		return;
	}

	if (list->node_count == 0) {
		list->first = to_push->first;
		list->last = to_push->last;
	} else {
		list->last->next = to_push->first;
		list->last = to_push->last;
	}
	list->node_count += to_push->node_count;
	list->total_size += to_push->total_size;
}
