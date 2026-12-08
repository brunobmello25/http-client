#include "base/base_arena.h"
#include "base/base_core.h"
#include "app/app.h"

#include <raylib.h>
#include <dlfcn.h>
#include <stdio.h>
#include <sys/stat.h>
#include <time.h>

#define LIBPATH "./app.so"

typedef struct {
	struct timespec last_modtime;
	app_loop_fn* app_loop;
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
		lib->app_loop = NULL;
	}

	lib->gamelib = dlopen(LIBPATH, RTLD_NOW | RTLD_LOCAL);
	if(!lib->gamelib) {
		fprintf(stderr, "DLOPEN ERR: %s\n", dlerror());
	}
	Assert(lib->gamelib);
	*(void**)(&lib->app_loop) = dlsym(lib->gamelib, "app_loop");
	Assert(lib->app_loop);
}

void reload_app(AppLib* lib, AppState* state) {
	if(!timespec_eq(get_file_timestamp(LIBPATH), lib->last_modtime)) {
		load_app(lib);
	}
}

Color to_raylib_color(Color32 c) {
	return (Color){c.r, c.g, c.b, c.a};
}

int main(void) {
	SetConfigFlags(FLAG_WINDOW_RESIZABLE);
	InitWindow(900, 600, "HTTP Client");

	AppLib applib = {0};
	load_app(&applib);

	Arena *permanent_arena = ArenaAlloc(MB(8));
	Arena *render_arena = ArenaAlloc(MB(8));
	AppState* appstate = PushStruct(permanent_arena, AppState);
	appstate->render_arena = render_arena;

	while (!WindowShouldClose()) {
		reload_app(&applib, appstate);

		applib.app_loop(appstate);

		BeginDrawing();
		for(RenderBlock* block = appstate->render_state.first_render_block; block; block = block->next_block) {
			for(i32 i = 0; i < block->command_count; i++) {
				RenderCommand* cmd = block->commands + i;

				switch (cmd->type) {
				case RC_Rectangle: {
					DrawRectangle(cmd->pos.x, cmd->pos.y, cmd->size.x, cmd->size.y, to_raylib_color(cmd->color));
				} break;
				}
				}
		}
		EndDrawing();
	}

	return 0;
}

#include "base/base_arena.c"
#include "base/base_string.c"
#include "os/os_core_linux.c"
