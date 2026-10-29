#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>
#include <SDL3_ttf/SDL_ttf.h>
#include <dlfcn.h>
#include <stdio.h>

#include "app/app.h"
#include "base/base_arena.h"
#include "base/base_core.h"
#include "os/os_core.h"
#include "renderer/font_sdl3.h"

#define CLAY_IMPLEMENTATION
#include "clay.h"

#include "./renderer/clay_renderer_sdl3.h"

typedef Clay_RenderCommandArray (*AppUpdateAndRenderFn)(AppState *, f32, i32,
														i32);

typedef struct {
	void *handle;
	AppUpdateAndRenderFn update_and_render;
	u64 loaded_write_time;
} AppCode;

static const char *APP_SO_PATH = "./app.so";

static void clay_error_handler(Clay_ErrorData error_data) {
	fprintf(stderr, "%s\n", error_data.errorText.chars);
}

static int app_reload(AppCode *app_code) {
	if (app_code->handle) {
		OS_UnloadSharedObject(app_code->handle);
	}

	void *handle = OS_LoadSharedObject(APP_SO_PATH);
	if (!handle) {
		fprintf(stderr, "Failed to load %s: %s\n", APP_SO_PATH, dlerror());
		app_code->handle = 0;
		app_code->update_and_render = 0;
		app_code->loaded_write_time = 0;
		return 0;
	}

	AppUpdateAndRenderFn update_and_render =
		(AppUpdateAndRenderFn)OS_GetSharedObjectSymbol(handle,
													   "app_update_and_render");

	if (!update_and_render) {
		fprintf(stderr, "Failed to find app_update_and_render in %s\n",
				APP_SO_PATH);
		OS_UnloadSharedObject(handle);
		return 0;
	}

	u64 write_time = OS_GetFileWriteTime(APP_SO_PATH);

	app_code->handle = handle;
	app_code->update_and_render = update_and_render;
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

typedef struct {
	i32 fps;
} DebugInfo;
void draw_debug_info(SDL_Renderer *renderer, i32 width, i32 height,
					 DebugInfo debug_info) {
	f32 new_scale = 1.5;
	f32 scale_x, scale_y;
	f32 x = (f32)(width / new_scale) - 20, y = 10 / new_scale;
	u8 r, g, b, a;

	SDL_GetRenderDrawColor(renderer, &r, &g, &b, &a);
	SDL_GetRenderScale(renderer, &scale_x, &scale_y);
	SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
	SDL_SetRenderScale(renderer, new_scale, new_scale);

	char buf[1024];

	sprintf(buf, "%d\n", debug_info.fps);
	SDL_RenderDebugText(renderer, x, y, buf);

	SDL_SetRenderScale(renderer, scale_x, scale_y);
	SDL_SetRenderDrawColor(renderer, r, g, b, a);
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

	Arena *permanent_arena = ArenaAlloc(GB(64), KB(512));
	Arena *frame_arena = ArenaAlloc(GB(64), KB(512));

	SDL_Window *window;
	SDL_Renderer *renderer;

	int screen_width = 1200, screen_height = 900;
	if (!SDL_CreateWindowAndRenderer("HTTP Client", screen_width, screen_height,
									 SDL_WINDOW_RESIZABLE, &window,
									 &renderer)) {
		return 1;
	}
	SDL_SetRenderVSync(renderer, 1);

	if (!SDL_StartTextInput(window)) {
		// TODO: consider not failing here and just running normally without
		// actual user input
		fprintf(stderr, "failed to start text input: %s\n", SDL_GetError());
		return 1;
	}

	TTF_TextEngine *ttf_text_engine = TTF_CreateRendererTextEngine(renderer);
	TTF_Font **fonts = PushArray(permanent_arena, TTF_Font *, 1);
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
			clay_memory_size, PushBytes(permanent_arena, clay_memory_size)),
		(Clay_Dimensions){.width = screen_width, .height = screen_height},
		(Clay_ErrorHandler){clay_error_handler});

	Clay_SetMeasureTextFunction(SDL_Clay_MeasureText, &renderer_data);

	AppState *app_state = PushStruct(permanent_arena, AppState);
	app_state->frame_arena = frame_arena;
	app_state->permanent_arena = permanent_arena;

	OS_File font_file = OS_ReadEntireFile(permanent_arena,
										  "./resources/Quicksand-Semibold.ttf");
	if (font_file.bytes)
		font_init(permanent_arena, font_file, renderer);

#ifdef HOT_RELOAD
	AppCode app_code = {0};
	if (!app_reload(&app_code)) {
		return 1;
	}
#endif

	u64 last_ticks, current_ticks;
	f32 dt = 0.0f;
	i32 is_running = 1;

	last_ticks = SDL_GetTicks();
	while (is_running) {
		i32 fps;

		{
			current_ticks = SDL_GetTicks();
			dt = (f32)(current_ticks - last_ticks) / 1000.0f;
			last_ticks = current_ticks;
			fps = 1 / dt;
		}

#ifdef HOT_RELOAD
		if (!app_check_reload(&app_code)) {
			is_running = 0;
			break;
		}
#endif

		{
			SDL_Event event;
			app_state->input_queue = (InputQueue){0};

			while (SDL_PollEvent(&event)) {

				switch (event.type) {
				case SDL_EVENT_QUIT: {
					is_running = 0;
				} break;
				case SDL_EVENT_WINDOW_RESIZED: {
					screen_width = event.window.data1;
					screen_height = event.window.data2;
				} break;
				case SDL_EVENT_KEY_DOWN: {
					InputKey key = INPUT_KEY_NONE;

					switch (event.key.key) {
					case SDLK_LEFT:
						key = INPUT_KEY_LEFT;
						break;
					case SDLK_RIGHT:
						key = INPUT_KEY_RIGHT;
						break;
					case SDLK_HOME:
						key = INPUT_KEY_HOME;
						break;
					case SDLK_END:
						key = INPUT_KEY_END;
						break;
					case SDLK_BACKSPACE:
						key = INPUT_KEY_BACKSPACE;
						break;
					case SDLK_DELETE:
						key = INPUT_KEY_DELETE;
						break;
					}

					if (key != INPUT_KEY_NONE) {
						InputEvent *input_event =
							PushStruct(frame_arena, InputEvent);
						input_event->kind = INPUT_EVENT_KEY;
						input_event->key = key;

						DLL_PUSH(&app_state->input_queue, input_event);
					}
				} break;
				case SDL_EVENT_TEXT_INPUT: {
					const char *text = event.text.text;
					usize len = strlen(text);
					u8 *bytes = PushArray(frame_arena, u8, len);
					MemoryCopy(bytes, text, len);

					InputEvent *input_event =
						PushStruct(frame_arena, InputEvent);
					input_event->kind = INPUT_EVENT_CHAR;
					input_event->bytes = bytes;
					input_event->len = len;

					DLL_PUSH(&app_state->input_queue, input_event);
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

			draw_debug_info(renderer, screen_width, screen_height,
							(DebugInfo){.fps = fps});

			SDL_RenderPresent(renderer);
		}

		ArenaClear(frame_arena);
	}

#ifdef HOT_RELOAD
	if (app_code.handle) {
		OS_UnloadSharedObject(app_code.handle);
	}
#endif

	return 0;
}

#include "./base/base_arena.c"
#include "./base/base_string.c"
#include "./os/os_core_linux.c"
#include "./renderer/font_sdl3.c"
#ifndef HOT_RELOAD
#include "./app/app.c"
#endif
