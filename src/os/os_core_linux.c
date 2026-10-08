#include "../base/base_arena.h"
#include "os_core.h"

#include <dlfcn.h>
#include <fcntl.h>
#include <stdio.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

u64 OS_PageSize(void) { return (u64)sysconf(_SC_PAGESIZE); }

void *OS_Reserve(u64 bytes) {
	u64 page = OS_PageSize();
	bytes = AlignPow2(bytes, page);
	void *ptr = mmap(0, bytes, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
	if (ptr == MAP_FAILED)
		return 0;
	return ptr;
}

void OS_Commit(void *ptr, u64 bytes) {
	u64 page = OS_PageSize();
	u64 offset = (u64)ptr % page;
	u64 aligned_ptr = (u64)ptr - offset;
	u64 aligned_bytes = bytes + offset;
	aligned_bytes = AlignPow2(aligned_bytes, page);
	mprotect((void *)aligned_ptr, aligned_bytes, PROT_READ | PROT_WRITE);
}

void OS_Decommit(void *ptr, u64 bytes) {
	u64 page = OS_PageSize();
	u64 offset = (u64)ptr % page;
	u64 aligned_ptr = (u64)ptr - offset;
	u64 aligned_bytes = bytes + offset;
	aligned_bytes = AlignPow2(aligned_bytes, page);
	mprotect((void *)aligned_ptr, aligned_bytes, PROT_NONE);
}

void OS_Release(void *ptr, u64 bytes) {
	u64 page = OS_PageSize();
	bytes = AlignPow2(bytes, page);
	munmap(ptr, bytes);
}

void *OS_LoadSharedObject(const char *path) {
	return dlopen(path, RTLD_NOW | RTLD_LOCAL);
}

void *OS_GetSharedObjectSymbol(void *handle, const char *name) {
	return dlsym(handle, name);
}

void OS_UnloadSharedObject(void *handle) { dlclose(handle); }

u64 OS_GetFileWriteTime(const char *path) {
	int fd = open(path, O_RDONLY);
	if (fd < 0)
		return 0;
	struct stat st;
	if (fstat(fd, &st) != 0) {
		close(fd);
		return 0;
	}
	close(fd);
	return (u64)st.st_mtim.tv_sec * 1000000000ull + (u64)st.st_mtim.tv_nsec;
}

OS_File OS_ReadEntireFile(Arena *arena, const char *path) {
	OS_File result = {0};

	FILE *fp = fopen(path, "rb");
	if (fp) {
		fseek(fp, 0, SEEK_END);
		// NOTE(windows): if we eventually convert this file to work generically
		// with windows and linux (probably wont), then we have a problem here
		// because ftell returns long, which is a signed 32 bit integer.
		i64 isize = ftell(fp);
		fseek(fp, 0, SEEK_SET);

		if (isize > 0) {
			u64 size = (u64)isize;
			u64 offset = ArenaOffset(arena);
			u8 *buf = PushBytesNonZero(arena, size);

			u64 total_read = 0;
			while (total_read < size) {
				u64 n = fread(buf + total_read, 1, size - total_read, fp);
				if (n == 0)
					break;
				total_read += n;
			}

			if (total_read == size) {
				result.size = size;
				result.bytes = buf;
			} else {
				ArenaPopTo(arena, offset);
			}
		}
	}

	if (fp)
		fclose(fp);
	return result;
}
