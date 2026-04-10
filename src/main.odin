package main

import rlimgui "../lib/imgui_impl_raylib"
import imgui "../lib/odin-imgui"
import rl "vendor:raylib"

main :: proc() {
	rl.SetConfigFlags({.WINDOW_RESIZABLE})
	rl.InitWindow(800, 600, "Unnamed HTTP Client")
	defer rl.CloseWindow()

	imgui.CreateContext(nil)
	defer imgui.DestroyContext(nil)

	io := imgui.GetIO()
	io.ConfigFlags |= {.DockingEnable}

	rlimgui.init()
	defer rlimgui.shutdown()

	quit := false
	for !rl.WindowShouldClose() && !quit {
		rl.BeginDrawing()
		defer rl.EndDrawing()
		rlimgui.begin()
		defer rlimgui.end()

		imgui.DockSpaceOverViewport(0, imgui.GetMainViewport(), {}, nil)

		if imgui.BeginMainMenuBar() {
			if imgui.BeginMenu("File") {
				if imgui.MenuItem("Exit", "Alt+F4") {
					quit = true
				}
				imgui.EndMenu()
			}
			imgui.EndMainMenuBar()
		}
	}
}
