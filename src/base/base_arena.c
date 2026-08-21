#include "base_arena.h"

#include "../os/os_core.h"
#include "base_core.h"

Arena *ArenaAlloc(u64 reserve_size, u64 commit_size) {
	// reserve size should consider size of arena struct
	reserve_size = AlignPow2(sizeof(Arena) + reserve_size, AlignOf(Arena));
	commit_size = AlignPow2(sizeof(Arena) + commit_size, AlignOf(Arena));

	void *base = OS_Reserve(reserve_size);
	OS_Commit(base, commit_size);

	Arena *arena = (Arena *)base;
	arena->current = arena;
	arena->offset = sizeof(Arena);
	arena->commited = commit_size;
	arena->reserved = reserve_size;
	return arena;
}

void ArenaRelease(Arena *arena) { OS_Release((void *)arena, arena->reserved); }

void *ArenaPushNonZero(Arena *arena, u64 size, u64 align) {
	u64 offset = AlignPow2(arena->offset, align);
	arena->offset = offset + size;
	return (u8 *)arena + offset;
}

void *ArenaPush(Arena *arena, u64 size, u64 align) {
	void *result = ArenaPushNonZero(arena, size, align);
	MemoryZero(result, size);
	return result;
}

u64 ArenaOffset(Arena *arena) { return arena->offset; }

void ArenaPopTo(Arena *arena, u64 offset) {
	if (offset < sizeof(Arena)) {
		offset = sizeof(Arena);
	}

	arena->offset = offset;
}

void ArenaPop(Arena *arena, u64 amount) {
	u64 pos_old = ArenaOffset(arena);
	u64 pos_new = pos_old;
	if (amount < pos_old) {
		pos_new = pos_old - amount;
	}
	ArenaPopTo(arena, pos_new);
}

void ArenaClear(Arena *arena) { ArenaPopTo(arena, sizeof(Arena)); }

Temp TempBegin(Arena *arena) {
	Temp temp = {0};
	temp.arena = arena;
	temp.original_offset = ArenaOffset(arena);
	return temp;
}

void TempEnd(Temp temp) { ArenaPopTo(temp.arena, temp.original_offset); }
