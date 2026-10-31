#include <stdlib.h>
#include "base_arena.h"
#include "base_core.h"

#define ARENA_HEADER_SIZE sizeof(Arena)

Arena *ArenaAlloc(u64 initial_capacity) {
	void *memory = calloc(sizeof(Arena) + initial_capacity, 1);
	Arena* arena = (Arena*)memory;
	arena->capacity = initial_capacity;
	arena->base = (void*)((Arena*)memory + 1);
	arena->offset = 0;
	return arena;
}

void ArenaRelease(Arena* arena) { 
	void* memory = (void*)(arena - 1);
	free(memory);
}

void* ArenaPush(Arena *arena, u64 size) {
	if(arena->offset + size > arena->capacity) {
		void* memory = (void*)(arena - 1);
		arena->capacity *= 1.5;
		memory = realloc(memory, arena->capacity);
		arena->base = (void*)((Arena*)memory + 1);
	}

	void *result = arena->base + arena->offset;
	MemoryZero(result, size);
	arena->offset += size;

	return result;
}

void ArenaClear(Arena *arena) { arena->offset = 0; }

Temp TempBegin(Arena *arena) {
	Temp temp = {0};
	temp.arena = arena;
	temp.original_offset = arena->offset;
	return temp;
}

void TempEnd(Temp temp) { temp.arena->offset = temp.original_offset; }
