#ifndef BASE_ARENA_H
#define BASE_ARENA_H

#include "base_core.h"

typedef struct Arena Arena;
struct Arena {};

Arena ArenaAlloc(u32 reserve, u32 commit);
void ArenaRelease(Arena *arena);
void ArenaPush(Arena *a, u32 size, u32 align);
void ArenaPushNonZero(Arena *a, u32 size, u32 align);
void ArenaPos(Arena *a, u32 size, u32 align);
void ArenaPopTo(Arena *a, u32 place);

#endif
