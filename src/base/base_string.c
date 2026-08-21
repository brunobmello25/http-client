#include "base_string.h"
#include "base_arena.h"
#include "base_math.h"

#include <stdlib.h>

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

u64 FindSubstr8(String8 haystack, String8 needle, u64 start_pos,
				MatchFlags flags) {
	u64 found_index = haystack.size;
	for (u64 i = start_pos; i <= haystack.size - needle.size; i += 1) {
		String8 test_substr = Substr8(haystack, R1U64(i, i + needle.size));
		if (Str8Match(needle, test_substr, flags)) {
			found_index = i;
			break;
		}
	}
	return found_index;
}

String8List Str8Split(Arena *arena, String8 string, u64 split_coun,
					  u64 split_count, String8 *splits) {

	String8List list = {0};

	u64 split_start = 0;
	for (u64 i = 0; i < string.size; i += 1) {
		b32 was_split = 0;
		for (u64 split_idx = 0; split_idx < split_count; split_idx += 1) {
			b32 match = 0;
			if (i + splits[split_idx].size <= string.size) {
				match = 1;
				for (u64 split_i = 0; split_i < splits[split_idx].size &&
									  i + split_i < string.size;
					 split_i += 1) {
					if (splits[split_idx].str[split_i] !=
						string.str[i + split_i]) {
						match = 0;
						break;
					}
				}
			}
			if (match) {
				String8 split_string =
					Str8(string.str + split_start, i - split_start);
				Str8ListPush(arena, &list, split_string);
				split_start = i + splits[split_idx].size;
				i += splits[split_idx].size - 1;
				was_split = 1;
				break;
			}
		}

		if (was_split == 0 && i == string.size - 1) {
			String8 split_string =
				Str8(string.str + split_start, i + 1 - split_start);
			Str8ListPush(arena, &list, split_string);
			break;
		}
	}

	return list;
}

String8 Str8ListJoin(Arena *arena, String8List list,
					 StringJoin *optional_params) {

	// rjf: setup join parameters
	StringJoin join = {0};
	if (optional_params != 0) {
		MemoryCopy(&join, optional_params, sizeof(join));
	}

	// rjf: calculate size & allocate
	u64 sep_count = 0;
	if (list.node_count > 1) {
		sep_count = list.node_count - 1;
	}
	String8 result = {0};
	result.size = (list.total_size + join.pre.size + sep_count * join.sep.size +
				   join.post.size);
	result.str = PushArrayNonZero(arena, u8, result.size + 1);

	// rjf: fill
	u8 *ptr = result.str;
	MemoryCopy(ptr, join.pre.str, join.pre.size);
	ptr += join.pre.size;
	for (String8Node *node = list.first; node; node = node->next) {
		MemoryCopy(ptr, node->string.str, node->string.size);
		ptr += node->string.size;
		if (node != list.last) {
			MemoryCopy(ptr, join.sep.str, join.sep.size);
			ptr += join.sep.size;
		}
	}
	MemoryCopy(ptr, join.post.str, join.post.size);
	ptr += join.post.size;

	// rjf: add null
	result.str[result.size] = 0;

	return result;
}

u64 U64FromStr8(String8 string, u32 radix) {
	Assert(2 <= radix && radix <= 16);
	local_persist u8 char_to_value[] = {
		0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0xFF,
		0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E,
		0x0F, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
	};
	u64 value = 0;
	for (u64 i = 0; i < string.size; i += 1) {
		value *= radix;
		u8 c = string.str[i];
		value += char_to_value[(c - 0x30) & 0x1F];
	}
	return value;
}

i64 CStyleIntFromStr8(String8 string) {
	u64 p = 0;

	// consume sign
	i64 sign = +1;
	if (p < string.size) {
		u8 c = string.str[p];
		if (c == '-') {
			sign = -1;
			p += 1;
		} else if (c == '+') {
			p += 1;
		}
	}

	// radix from prefix
	u64 radix = 10;
	if (p < string.size) {
		u8 c0 = string.str[p];
		if (c0 == '0') {
			p += 1;
			radix = 8;
			if (p < string.size) {
				u8 c1 = string.str[p];
				if (c1 == 'x') {
					p += 1;
					radix = 16;
				} else if (c1 == 'b') {
					p += 1;
					radix = 2;
				}
			}
		}
	}

	// consume integer "digits"
	String8 digits_substr = Str8Skip(string, p);
	u64 n = U64FromStr8(digits_substr, radix);

	// combine result
	i64 result = sign * n;
	return result;
}

f64 F64FromStr8(String8 string) {
	char str[64];
	u64 str_size = string.size;
	if (str_size > sizeof(str) - 1) {
		str_size = sizeof(str) - 1;
	}
	MemoryCopy(str, string.str, str_size);
	str[str_size] = 0;
	return atof(str);
}
