#include <raylib.h>
#include <dlfcn.h>
#include <stdio.h>
#include <sys/stat.h>

#include "base/base_arena.h"
#include "base/base_core.h"

#include "./app/app.h"

#define LIBPATH "./app.so"

typedef struct {
	struct timespec last_modtime;
	app_init_fn* app_init;
	app_should_loop_fn* app_should_loop;
	app_loop_fn* app_loop;
	app_set_state_fn* app_set_state;
	void* gamelib;
} AppLib;

struct timespec get_file_timestamp(const char* path) {
	struct timespec result = {0};

	struct stat filestat;
	if(stat(path, &filestat) == 0) {
		result = filestat.st_mtim;
	}

	return result;
}

b32 timespec_eq(struct timespec a, struct timespec b) {
	return a.tv_sec == b.tv_sec && a.tv_nsec == b.tv_nsec;
}

void load_app(AppLib* lib) {
	if(lib->gamelib) {
		dlclose(lib->gamelib);
		lib->app_init = NULL;
		lib->app_should_loop = NULL;
		lib->app_loop = NULL;
		lib->app_set_state = NULL;
	}

	lib->gamelib = dlopen(LIBPATH, RTLD_NOW | RTLD_LOCAL);
	if(!lib->gamelib) {
		fprintf(stderr, "DLOPEN ERR: %s\n", dlerror());
	}
	Assert(lib->gamelib);
	lib->app_init = dlsym(lib->gamelib, "app_init");
	lib->app_should_loop = dlsym(lib->gamelib, "app_should_loop");
	lib->app_loop = dlsym(lib->gamelib, "app_loop");
	lib->app_set_state = dlsym(lib->gamelib, "app_set_state");
	Assert(lib->app_init);
	Assert(lib->app_should_loop);
	Assert(lib->app_loop);
	Assert(lib->app_set_state);
}

void reload_app(AppLib* lib, AppState* state) {
	if(!timespec_eq(get_file_timestamp(LIBPATH), lib->last_modtime)) {
		load_app(lib);
		lib->app_set_state(state);
	}
}

int main(void) {
	InitWindow(900, 600, "HTTP Client");

	Arena *permanent_arena = ArenaAlloc(KB(512));
	Arena *frame_arena = ArenaAlloc(KB(512));

	AppLib applib = {0};
	load_app(&applib);

	AppState* appstate = applib.app_init(permanent_arena, frame_arena);

	while (applib.app_should_loop()) {
		reload_app(&applib, appstate);
		applib.app_loop();
	}

	return 0;
}

#include "base/base_arena.c"
#include "base/base_string.c"
