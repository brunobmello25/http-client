#ifndef BASE_STRING_H
#define BASE_STRING_H

#include "base_arena.h"
#include "base_core.h"
#include "base_math.h"

#include <stdarg.h>

#define STB_SPRINTF_IMPLEMENTATION
#define STB_SPRINTF_DECORATE(name) ts_stbsp_##name
#include "../third_party/stb_sprintf.h"

typedef struct String32 String32;
struct String32 {
	u32 *str;
	u64 size;
};

typedef struct String8 String8;
struct String8 {
	u8 *str;
	u64 size;
};

typedef struct String8Node String8Node;
struct String8Node {
	String8Node *next;
	String8 string;
};

typedef struct String8List String8List;
struct String8List {
	String8Node *first;
	String8Node *last;
	u64 node_count, total_size;
};

typedef u32 MatchFlags;
enum { // TODO: clang-format this
	MatchFlag_CaseInsensitive = (1 << 0),
	MatchFlag_RightSideSloppy = (1 << 1),
	MatchFlag_SlashInsensitive = (1 << 2),
	MatchFlag_FindLast = (1 << 3),
	MatchFlag_KeepEmpties = (1 << 4),
};

typedef struct StringJoin StringJoin;
struct StringJoin {
	String8 pre, sep, post;
};

typedef struct DecodedCodepoint DecodedCodepoint;
struct DecodedCodepoint {
	u32 codepoint;
	u32 advance;
};

// basic constructors
root_function b32 CharIsSpace(u8 ch);
root_function u8 CharToLower(u8 ch);
root_function u8 CharToForwardSlash(u8 ch);
root_function u64 CalculateCStringLength(char *cstring);
root_function String8 Str8(u8 *str, u64 size);
#define Str8C(cstr) Str8((u8 *)(cstr), CalculateCStringLength(cstr))
#define Str8Lit(s) Str8((u8 *)(s), sizeof(s) - 1)
#define Str8LitComp(s) {(u8 *)(s), sizeof(s) - 1}
root_function String32 Str32(u32 *str, u64 size);
root_function String32 Str32From8(Arena *arena, String8 str);

// substrings
root_function String8 Substr8(String8 string, Rng1U64 rng);
root_function String8 Str8Skip(String8 string, u64 min);
root_function String8 Str8Chop(String8 string, u64 nmax);
root_function String8 Prefix8(String8 string, u64 size);
root_function String8 Suffix8(String8 string, u64 size);
root_function u64 FindSubstr8(String8 haystack, String8 needle, u64 start_pos,
							  MatchFlags flags);

// matching
root_function b32 Str8Match(String8 a, String8 b, MatchFlags flags);
root_function u64 FindSubstr8(String8 haystack, String8 needle, u64 start_pos,
							  MatchFlags flags);
root_function String8List Str8Split(Arena *arena, String8 string, u64 split_count,
								   String8 *splits);
root_function String8 Str8ListJoin(Arena *arena, String8List list,
								  StringJoin *optional_params);

// skip/chop helpers
root_function String8 Str8SkipWhitespace(String8 string);
root_function String8 Str8ChopWhitespace(String8 string);
root_function String8 Str8SkipChopWhitespace(String8 string);

// string lists
#define Str8ListFirst(list)                                                    \
	((list)->first != 0 ? ((list)->first->string) : (Str8Lit("")))
root_function void Str8ListPushNode(String8List *list, String8Node *n);
root_function void Str8ListPush(Arena *arena, String8List *list, String8 string);
root_function void Str8ListConcatInPlace(String8List *list, String8List *to_push);

// numeric conversions
root_function u64 U64FromStr8(String8 string, u32 radix);
root_function i64 CStyleIntFromStr8(String8 string);
root_function f64 F64FromStr8(String8 string);

//
//- rjf: Allocation
root_function String8 PushStr8Copy(Arena *arena, String8 string);
root_function String8 PushStr8FillByte(Arena *arena, u64 size, u8 byte);
root_function String8 PushStr8FV(Arena *arena, char *fmt, va_list args);
root_function String8 PushStr8F(Arena *arena, char *fmt, ...);

root_function DecodedCodepoint DecodeCodepointFromUtf8(u8 *str, u64 max);

#endif
