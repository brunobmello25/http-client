#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>
#include <SDL3_ttf/SDL_ttf.h>
#include <stdio.h>

#include "base/base_arena.h"
#include "base/base_core.h"

#define CLAY_IMPLEMENTATION
#include "clay.h"

#include "clay_renderer_sdl3.h"

/* #define GLSL_VERSION "#version 330 core" */
/* #define CLAY_RENDERER_GLES3_IMPLEMENTATION */
/* #include "clay_renderer_gles3.h" */
/* #define STB_IMAGE_IMPLEMENTATION */
/* #define STB_TRUETYPE_IMPLEMENTATION */
/* #include "clay_renderer_gles3_loader_stb.h" */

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
									 0, &window, &renderer)) {
		return 1;
	}

	TTF_Font **fonts = PushArray(app_arena, TTF_Font *, 1);
	fonts[0] = TTF_OpenFont("resources/Quicksand-Semibold.ttf", 16);
	TTF_TextEngine *ttf_text_engine =
		TTF_CreateSurfaceTextEngine(); // TODO: sla?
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
				if (event.type == SDL_EVENT_QUIT) {
					is_running = 0;
				}
			}
		}

		SDL_RenderClear(renderer);

		{
			Clay_SetLayoutDimensions((Clay_Dimensions){
				.width = screen_width, .height = screen_height});
		}

		{
			Clay_Sizing layout_expand = {
				.width = CLAY_SIZING_GROW(),
				.height = CLAY_SIZING_GROW(),
			};

			Clay_ElementDeclaration contentBackground = {
				.backgroundColor = {90, 90, 90, 255},
				.cornerRadius = CLAY_CORNER_RADIUS(8),
			};

			Clay_BeginLayout();
			CLAY(CLAY_ID("OuterContainer"),
				 {.backgroundColor = {43, 41, 51, 255},
				  .layout = {.childGap = 16,
							 .padding = {16, 16, 16, 16},
							 .layoutDirection = CLAY_TOP_TO_BOTTOM,
							 .sizing = layout_expand}}) {
				CLAY(CLAY_ID("HeaderBar"),
					 {.backgroundColor = contentBackground.backgroundColor,
					  .cornerRadius = contentBackground.cornerRadius,
					  .layout = {.sizing = {
									 .width = CLAY_SIZING_GROW(),
									 .height = CLAY_SIZING_FIXED(60),
								 }}}) {}

				CLAY(CLAY_ID("LowerContent"),
					 {.layout = {.childGap = 16, .sizing = layout_expand}}) {
					CLAY(CLAY_ID("Sidebar"),
						 {.backgroundColor = contentBackground.backgroundColor,
						  .cornerRadius = contentBackground.cornerRadius,
						  .layout = {.sizing = {
										 .width = CLAY_SIZING_FIXED(250),
										 .height = CLAY_SIZING_GROW(),
									 }}}) {}

					CLAY(CLAY_ID("MainContent"),
						 {.backgroundColor = contentBackground.backgroundColor,
						  .cornerRadius = contentBackground.cornerRadius,
						  .layout = {.sizing = layout_expand}}) {}
				}
			}
			Clay_RenderCommandArray render_commands = Clay_EndLayout(dt);
			SDL_Clay_RenderClayCommands(&renderer_data, &render_commands);
		}

		SDL_RenderPresent(renderer);
	}

	return 0;
}

#include "./base/base_arena.c"
#include "./os/os_core_linux.c"
