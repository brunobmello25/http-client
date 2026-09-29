#include "glad.h"

#include <GLFW/glfw3.h>
#include <stdio.h>

#include "base/base_arena.h"
#include "base/base_core.h"

#define CLAY_IMPLEMENTATION
#include "clay.h"

#define GLSL_VERSION "#version 330 core"
#define CLAY_RENDERER_GLES3_IMPLEMENTATION
#include "clay_renderer_gles3.h"
#define STB_IMAGE_IMPLEMENTATION
#define STB_TRUETYPE_IMPLEMENTATION
#include "clay_renderer_gles3_loader_stb.h"

const Clay_Color COLOR_LIGHT = (Clay_Color){224, 215, 210, 255};
const Clay_Color COLOR_RED = (Clay_Color){168, 66, 28, 255};
const Clay_Color COLOR_ORANGE = (Clay_Color){225, 138, 50, 255};

static void glfw_error_callback(int error, const char *description) {
	fprintf(stderr, "Error: %s\n", description);
}

static void glfw_key_callback(GLFWwindow *window, int key, int scancode,
							  int action, int mods) {
	if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
		glfwSetWindowShouldClose(window, 1);
	}
}

static void clay_error_handler(Clay_ErrorData error_data) {
	fprintf(stderr, "%s\n", error_data.errorText.chars);
}

int main(void) {
	glfwSetErrorCallback(glfw_error_callback);

	if (!glfwInit()) {
		exit(1);
	};

	Arena *app_arena = ArenaAlloc(GB(64), KB(512));

	int screen_width = 1200, screen_height = 900;
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	GLFWwindow *window =
		glfwCreateWindow(screen_width, screen_height, "HTTP Client", 0, 0);
	if (!window)
		exit(1);

	glfwSetKeyCallback(window, glfw_key_callback);
	glfwMakeContextCurrent(window);
	gladLoadGL();
	glfwSwapInterval(1);

	u64 clay_memory_size = Clay_MinMemorySize();
	Clay_Initialize(
		Clay_CreateArenaWithCapacityAndMemory(
			clay_memory_size, PushBytes(app_arena, clay_memory_size)),
		(Clay_Dimensions){.width = screen_width, .height = screen_height},
		(Clay_ErrorHandler){clay_error_handler});

	Gles3_Renderer renderer = {0};
	Gles3_Initialize(&renderer, 1024);

	f64 previous_time = glfwGetTime();
	while (!glfwWindowShouldClose(window)) {
		f32 dt = glfwGetTime() - previous_time;

		{
			glfwGetFramebufferSize(window, &screen_width, &screen_height);
			glViewport(0, 0, screen_width, screen_height);
			glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
			glClear(GL_COLOR_BUFFER_BIT);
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
			Gles3_Render(&renderer, render_commands, 0);
		}

		glfwPollEvents();
		glfwSwapBuffers(window);
	}

	glfwDestroyWindow(window);
	glfwTerminate();

	return 0;
}

#include "./base/base_arena.c"
#include "./os/os_core_linux.c"
