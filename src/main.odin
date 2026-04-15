package main

import rlimgui "../lib/imgui_impl_raylib"
import imgui "../lib/odin-imgui"
import client "./client"
import rl "vendor:raylib"

main :: proc() {
	rl.SetConfigFlags({.WINDOW_RESIZABLE})
	rl.InitWindow(800, 600, "HTTP Client")
	defer rl.CloseWindow()

	imgui.CreateContext(nil)
	defer imgui.DestroyContext(nil)

	io := imgui.GetIO()
	io.ConfigFlags |= {.DockingEnable}

	rlimgui.init()
	defer rlimgui.shutdown()

	cs := client.init()

	for !rl.WindowShouldClose() && !cs.should_quit {
		rl.BeginDrawing()
		defer rl.EndDrawing()
		rlimgui.begin()
		defer rlimgui.end()

		rl.ClearBackground(rl.BLACK)

		client.update(&cs)
		client.draw(&cs)
	}
}
