#include "glad.h"

#include <GLFW/glfw3.h>
#include <stdio.h>
#include <stdlib.h>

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
	Clay_Arena arena = Clay_CreateArenaWithCapacityAndMemory(
		clay_memory_size, malloc(clay_memory_size));

	Clay_Initialize(
		arena,
		(Clay_Dimensions){.width = screen_width, .height = screen_height},
		(Clay_ErrorHandler){clay_error_handler});
	Clay_SetMeasureTextFunction(Clay__MeasureText, 0);

	Gles3_Renderer renderer = {0};
	Gles3_Initialize(&renderer, 1024);
	Gles3_SetRenderTextFunction(&renderer, Stb_RenderText, 0);

	f64 previous_time = glfwGetTime();
	while (!glfwWindowShouldClose(window)) {
		glfwGetFramebufferSize(window, &screen_width, &screen_height);

		glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
		glClear(GL_COLOR_BUFFER_BIT);

		f64 time = glfwGetTime();
		f32 dt = time - previous_time;

		glViewport(0, 0, screen_width, screen_height);

		Clay_SetLayoutDimensions((Clay_Dimensions){
			.width = screen_width, .height = screen_height}); // TODO: variable

		Clay_BeginLayout();

		// An example of laying out a UI with a fixed width sidebar and
		// flexible width main content
		CLAY(CLAY_ID("OuterContainer"),
			 {.layout = {.sizing = {CLAY_SIZING_GROW(0), CLAY_SIZING_GROW(0)},
						 .padding = CLAY_PADDING_ALL(16),
						 .childGap = 16},
			  .backgroundColor = {250, 250, 255, 255}}) {
			CLAY(CLAY_ID("SideBar"),
				 {.layout = {.layoutDirection = CLAY_TOP_TO_BOTTOM,
							 .sizing = {.width = CLAY_SIZING_FIXED(300),
										.height = CLAY_SIZING_GROW(0)},
							 .padding = CLAY_PADDING_ALL(16),
							 .childGap = 16},
				  .backgroundColor = COLOR_LIGHT}) {
				CLAY(CLAY_ID("ProfilePictureOuter"),
					 {.layout = {.sizing = {.width = CLAY_SIZING_GROW(0)},
								 .padding = CLAY_PADDING_ALL(16),
								 .childGap = 16,
								 .childAlignment = {.y = CLAY_ALIGN_Y_CENTER}},
					  .backgroundColor = COLOR_RED}) {

					CLAY_TEXT(
						CLAY_STRING("Clay - UI Library"),
						{.fontSize = 24, .textColor = {255, 255, 255, 255}});
				}

				CLAY(CLAY_ID("MainContent"),
					 {.layout = {.sizing = {.width = CLAY_SIZING_GROW(0),
											.height = CLAY_SIZING_GROW(0)}},
					  .backgroundColor = COLOR_LIGHT}) {}
			}
		}

		Clay_RenderCommandArray render_commands = Clay_EndLayout(dt);
		Gles3_Render(&renderer, render_commands, 0);

		glfwPollEvents();
		glfwSwapBuffers(window);
	}

	glfwDestroyWindow(window);
	glfwTerminate();

	return 0;
}
