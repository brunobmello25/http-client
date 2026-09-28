#include <GLFW/glfw3.h>
#include <stdio.h>
#include <stdlib.h>

#include "base/base_core.h"

static void glfw_error_callback(int error, const char *description) {
	fprintf(stderr, "Error: %s\n", description);
}

static void glfw_key_callback(GLFWwindow *window, int key, int scancode,
							  int action, int mods) {
	if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
		glfwSetWindowShouldClose(window, 1);
	}
}

int main(void) {
	glfwSetErrorCallback(glfw_error_callback);

	if (!glfwInit()) {
		exit(1);
	};

	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	GLFWwindow *window = glfwCreateWindow(1200, 900, "HTTP Client", 0, 0);
	if (!window)
		exit(1);

	glfwSetKeyCallback(window, glfw_key_callback);

	glfwMakeContextCurrent(window);

	f64 time = glfwGetTime();
	while (!glfwWindowShouldClose(window)) {
		glfwPollEvents();
		glfwSwapBuffers(window);
	}

	glfwDestroyWindow(window);
	glfwTerminate();

	return 0;
}
