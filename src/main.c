#include <raylib.h>

int main(void) {
	InitWindow(900, 600, "HTTP Client");

	while (!WindowShouldClose()) {
		BeginDrawing();
		ClearBackground(GRAY);
		EndDrawing();
	}

	return 0;
}
