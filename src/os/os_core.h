#ifndef OS_CORE_H
#define OS_CORE_H

#include "../base/base_arena.h"
#include "../base/base_core.h"

typedef struct {
	u8 *bytes;
	u64 size;
} OS_File;

u64 OS_PageSize(void);
void *OS_Reserve(u64 bytes);
void OS_Commit(void *ptr, u64 bytes);
void OS_Decommit(void *ptr, u64 bytes);
void OS_Release(void *ptr, u64 bytes);

void *OS_LoadSharedObject(const char *path);
void *OS_GetSharedObjectSymbol(void *handle, const char *name);
void OS_UnloadSharedObject(void *handle);
u64 OS_GetFileWriteTime(const char *path);

OS_File OS_ReadEntireFile(Arena *arena, const char *path);

#endif
