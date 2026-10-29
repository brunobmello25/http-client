#ifndef BASE_ARENA_H
#define BASE_ARENA_H

#include "base_core.h"

typedef struct Arena Arena;
struct Arena {
	void* base;
	u64 offset;
	u64 capacity;
};

Arena *ArenaAlloc(u64 initial_capacity);
void ArenaRelease(Arena *arena);
void *ArenaPush(Arena *arena, u64 size);
void *ArenaPushNonZero(Arena *arena, u64 size);
u64 ArenaOffset(Arena *arena);
void ArenaPopTo(Arena *arena, u64 offset);
void ArenaPop(Arena *arena, u64 amount);
void ArenaClear(Arena *arena);

typedef struct Temp Temp;
struct Temp {
	Arena *arena;
	u64 original_offset;
};

Temp TempBegin(Arena *arena);
void TempEnd(Temp temp);

#define PushArray(a, T, c) (T *)ArenaPush(a, sizeof(T) * (c))
#define PushStruct(a, T) (T *)ArenaPush(a, sizeof(T))

#endif
