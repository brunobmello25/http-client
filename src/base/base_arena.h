#ifndef BASE_ARENA_H
#define BASE_ARENA_H

#include "base_core.h"

typedef struct Arena Arena;
struct Arena {
	Arena *current;
	u64 offset;
	u64 commited;
	u64 reserved;
};

root_function Arena *ArenaAlloc(u64 reserve_size, u64 commit_size);
root_function void ArenaRelease(Arena *arena);
root_function void *ArenaPush(Arena *arena, u64 size, u64 align);
root_function void *ArenaPushNonZero(Arena *arena, u64 size, u64 align);
root_function u64 ArenaOffset(Arena *arena);
root_function void ArenaPopTo(Arena *arena, u64 offset);
root_function void ArenaPop(Arena *arena, u64 amount);
root_function void ArenaClear(Arena *arena);

typedef struct Temp Temp;
struct Temp {
	Arena *arena;
	u64 original_offset;
};

root_function Temp TempBegin(Arena *arena);
root_function void TempEnd(Temp temp);

#define PushArray(a, T, c) (T *)ArenaPush(a, sizeof(T) * (c), AlignOf(T))
#define PushArrayNonZero(a, T, c)                                              \
	(T *)ArenaPushNonZero(a, sizeof(T) * (c), AlignOf(T))

#define PushStruct(a, T) (T *)ArenaPush(a, sizeof(T), AlignOf(T))

#endif
