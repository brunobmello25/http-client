#ifndef OS_CORE_H
#define OS_CORE_H

#include "../base/base_core.h"

typedef struct OS_Handle OS_Handle;
struct OS_Handle {
	u64 u64[1];
};

u64 OS_PageSize(void);
OS_Handle OS_HandleFromPointer(void *p);
void *OS_Reserve(u64 bytes);
void OS_Commit(void *ptr, u64 bytes);
void OS_Decommit(void *ptr, u64 bytes);
void OS_Release(void *ptr, u64 bytes);
void OS_PresentPixels(OS_Handle window, void *pixels, i32 width, i32 height);
b32 OS_HandleMatch(OS_Handle a, OS_Handle b);

#endif
