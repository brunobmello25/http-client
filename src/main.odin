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

	layout_initialized := false

	quit := false
	for !rl.WindowShouldClose() && !quit {
		rl.BeginDrawing()
		defer rl.EndDrawing()
		rlimgui.begin()
		defer rlimgui.end()

		dockspace_id := imgui.DockSpaceOverViewport(0, imgui.GetMainViewport(), {}, nil)

		if !layout_initialized {
			layout_initialized = true

			imgui.DockBuilderRemoveNode(dockspace_id)
			// 1<<10 = ImGuiDockNodeFlags_DockSpace (internal flag, not exposed in public bindings)
			imgui.DockBuilderAddNode(dockspace_id, transmute(imgui.DockNodeFlags)i32(1 << 10))
			imgui.DockBuilderSetNodeSize(dockspace_id, imgui.GetMainViewport().Size)

			dock_main: imgui.ID
			dock_sidebar := imgui.DockBuilderSplitNode(dockspace_id, .Left, 0.2, nil, &dock_main)

			imgui.DockBuilderDockWindow("Sidebar", dock_sidebar)
			imgui.DockBuilderDockWindow("Main", dock_main)
			imgui.DockBuilderFinish(dockspace_id)
		}

		if imgui.BeginMainMenuBar() {
			if imgui.BeginMenu("File") {
				if imgui.MenuItem("Exit", "Alt+F4") {
					quit = true
				}
				imgui.EndMenu()
			}
			imgui.EndMainMenuBar()
		}

		imgui.Begin("Sidebar")
		imgui.End()

		imgui.Begin("Main")
		imgui.End()
	}
}
