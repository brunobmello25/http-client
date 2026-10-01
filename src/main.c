#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>
#include <SDL3_ttf/SDL_ttf.h>
#include <stdio.h>

#include "app/app.h"
#include "base/base_arena.h"
#include "base/base_core.h"

#define CLAY_IMPLEMENTATION
#include "clay.h"

#include "clay_renderer_sdl3.h"

const Clay_Color COLOR_LIGHT = (Clay_Color){224, 215, 210, 255};
const Clay_Color COLOR_RED = (Clay_Color){168, 66, 28, 255};
const Clay_Color COLOR_ORANGE = (Clay_Color){225, 138, 50, 255};

static void clay_error_handler(Clay_ErrorData error_data) {
	fprintf(stderr, "%s\n", error_data.errorText.chars);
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

	u64 last_ticks = SDL_GetTicks();
	f32 dt = 0.0f;
	i32 is_running = 1;
	while (is_running) {
		u64 current_ticks = SDL_GetTicks();
		dt = (f32)(current_ticks - last_ticks) / 1000.0f;
		last_ticks = current_ticks;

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

			Clay_RenderCommandArray render_commands = app_update_and_render(
				app_state, dt, screen_width, screen_height);
			SDL_Clay_RenderClayCommands(&renderer_data, &render_commands);

			SDL_RenderPresent(renderer);
		}
	}

	return 0;
}

#include "./app/app.c"
#include "./base/base_arena.c"
#include "./os/os_core_linux.c"
