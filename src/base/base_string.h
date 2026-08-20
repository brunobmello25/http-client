#ifndef BASE_STRING_H
#define BASE_STRING_H

#include "base_arena.h"
#include "base_core.h"
#include "base_math.h"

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

// basic constructors
b32 CharIsSpace(u8 ch);
u8 CharToLower(u8 ch);
u8 CharToForwardSlash(u8 ch);
u64 CalculateCStringLength(char *cstring);
String8 Str8(u8 *str, u64 size);
#define Str8C(cstr) Str8((u8 *)(cstr), CalculateCStringLength(cstr))
#define Str8Lit(s) Str8((u8 *)(s), sizeof(s) - 1)

// substrings
String8 Substr8(String8 string, Rng1U64 rng);
String8 Str8Skip(String8 string, u64 min);
String8 Str8Chop(String8 string, u64 nmax);
String8 Prefix8(String8 string, u64 size);
String8 Suffix8(String8 string, u64 size);

// matching
b32 Str8Match(String8 a, String8 b, MatchFlags flags);

// skip/chop helpers
String8 Str8SkipWhitespace(String8 string);
String8 Str8ChopWhitespace(String8 string);
String8 Str8SkipChopWhitespace(String8 string);

// string lists
#define Str8ListFirst(list)                                                    \
	((list)->first != 0 ? ((list)->first->string) : (Str8Lit("")))
void Str8ListPushNode(String8List *list, String8Node *n);
void Str8ListPush(Arena *arena, String8List *list, String8 string);
void Str8ListConcatInPlace(String8List *list, String8List *to_push);

#endif
