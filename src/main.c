#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>
#include <SDL3_ttf/SDL_ttf.h>
#include <dlfcn.h>
#include <stdio.h>

#include "app/app.h"
#include "base/base_arena.h"
#include "base/base_core.h"
#include "os/os_core.h"

#define CLAY_IMPLEMENTATION
#include "clay.h"

#include "clay_renderer_sdl3.h"

typedef Clay_RenderCommandArray (*AppUpdateAndRenderFn)(AppState *, f32, i32,
														i32);

typedef struct {
	void *handle;
	AppUpdateAndRenderFn update_and_render;
	void (*set_context)(Clay_Context *);
	u64 loaded_write_time;
} AppCode;

static const char *APP_SO_PATH = "./app.so";

static void clay_error_handler(Clay_ErrorData error_data) {
	fprintf(stderr, "%s\n", error_data.errorText.chars);
}

static int app_reload(AppCode *app_code) {
	Clay_Context *context = Clay_GetCurrentContext();

	if (app_code->handle) {
		OS_UnloadSharedObject(app_code->handle);
	}

	void *handle = OS_LoadSharedObject(APP_SO_PATH);
	if (!handle) {
		fprintf(stderr, "Failed to load %s: %s\n", APP_SO_PATH, dlerror());
		app_code->handle = 0;
		app_code->update_and_render = 0;
		app_code->set_context = 0;
		app_code->loaded_write_time = 0;
		return 0;
	}

	AppUpdateAndRenderFn update_and_render =
		(AppUpdateAndRenderFn)OS_GetSharedObjectSymbol(handle,
													   "app_update_and_render");
	void (*set_context)(Clay_Context *) =
		(void (*)(Clay_Context *))OS_GetSharedObjectSymbol(
			handle, "Clay_SetCurrentContext");

	if (!update_and_render) {
		fprintf(stderr, "Failed to find app_update_and_render in %s\n",
				APP_SO_PATH);
		OS_UnloadSharedObject(handle);
		return 0;
	}

	if (set_context) {
		set_context(context);
	}

	u64 write_time = OS_GetFileWriteTime(APP_SO_PATH);

	app_code->handle = handle;
	app_code->update_and_render = update_and_render;
	app_code->set_context = set_context;
	app_code->loaded_write_time = write_time;

	return 1;
}

static int app_check_reload(AppCode *app_code) {
	u64 current_write_time = OS_GetFileWriteTime(APP_SO_PATH);
	if (current_write_time > app_code->loaded_write_time) {
		return app_reload(app_code);
	}
	return 1;
}

int main(void) {
	if (!SDL_Init(SDL_INIT_VIDEO)) {
		fprintf(stderr, "%s\n", SDL_GetError());
		return 1;
	}

	if (!TTF_Init()) {
		fprintf(stderr, "%s\n", SDL_GetError());
		return 1;
	}

	Arena *app_arena = ArenaAlloc(GB(64), KB(512));

	SDL_Window *window;
	SDL_Renderer *renderer;

	int screen_width = 1200, screen_height = 900;
	if (!SDL_CreateWindowAndRenderer("HTTP Client", screen_width, screen_height,
									 SDL_WINDOW_RESIZABLE, &window,
									 &renderer)) {
		return 1;
	}

	TTF_TextEngine *ttf_text_engine = TTF_CreateRendererTextEngine(renderer);
	TTF_Font **fonts = PushArray(app_arena, TTF_Font *, 1);
	// TODO: embed font in the compiled binary instead of loading it from disk
	fonts[0] = TTF_OpenFont("resources/Quicksand-Semibold.ttf",
							// TODO: why specify  here
							16);

	Clay_SDL3RendererData renderer_data = {0};
	renderer_data.textEngine = ttf_text_engine;
	renderer_data.renderer = renderer;
	renderer_data.fonts = fonts;

	u64 clay_memory_size = Clay_MinMemorySize();
	Clay_Initialize(
		Clay_CreateArenaWithCapacityAndMemory(
			clay_memory_size, PushBytes(app_arena, clay_memory_size)),
		(Clay_Dimensions){.width = screen_width, .height = screen_height},
		(Clay_ErrorHandler){clay_error_handler});

	Clay_SetMeasureTextFunction(SDL_Clay_MeasureText, &renderer_data);

	AppState *app_state = PushStruct(app_arena, AppState);

#ifdef HOT_RELOAD
	AppCode app_code = {0};
	if (!app_reload(&app_code)) {
		return 1;
	}
#endif

	u64 last_ticks = SDL_GetTicks();
	f32 dt = 0.0f;
	i32 is_running = 1;
	while (is_running) {
		u64 current_ticks = SDL_GetTicks();
		dt = (f32)(current_ticks - last_ticks) / 1000.0f;
		last_ticks = current_ticks;

#ifdef HOT_RELOAD
		if (!app_check_reload(&app_code)) {
			is_running = 0;
			break;
		}
#endif

		{
			SDL_Event event;
			while (SDL_PollEvent(&event)) {
				switch (event.type) {
				case SDL_EVENT_QUIT: {
					is_running = 0;
				} break;
				case SDL_EVENT_WINDOW_RESIZED: {
					screen_width = event.window.data1;
					screen_height = event.window.data2;
				} break;
				}
			}
		}

		{
			f32 mouse_x, mouse_y;
			SDL_MouseButtonFlags mouse_pointer_state =
				SDL_GetMouseState(&mouse_x, &mouse_y);

			Clay_SetLayoutDimensions((Clay_Dimensions){
				.width = screen_width, .height = screen_height});
			Clay_SetPointerState((Clay_Vector2){.x = mouse_x, .y = mouse_y},
								 mouse_pointer_state & SDL_BUTTON_LMASK);
		}

		{
			SDL_RenderClear(renderer);

#ifdef HOT_RELOAD
			Clay_RenderCommandArray render_commands =
				app_code.update_and_render(app_state, dt, screen_width,
										   screen_height);
#else
			Clay_RenderCommandArray render_commands = app_update_and_render(
				app_state, dt, screen_width, screen_height);
#endif
			SDL_Clay_RenderClayCommands(&renderer_data, &render_commands);

			SDL_RenderPresent(renderer);
		}
	}

#ifdef HOT_RELOAD
	if (app_code.handle) {
		OS_UnloadSharedObject(app_code.handle);
	}
#endif

	return 0;
}

#include "./base/base_arena.c"
#include "./os/os_core_linux.c"
#ifndef HOT_RELOAD
#include "./app/app.c"
#endif
