package main

import rlimgui "../lib/imgui_impl_raylib"
import imgui "../lib/odin-imgui"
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
			imgui.DockBuilderAddNode(dockspace_id, imgui.DockNodeFlags_DockSpace)
			imgui.DockBuilderSetNodeSize(dockspace_id, imgui.GetMainViewport().Size)

			dock_main: imgui.ID
			dock_sidebar := imgui.DockBuilderSplitNode(dockspace_id, .Left, 0.2, nil, &dock_main)

			imgui.DockBuilderDockWindow("Sidebar", dock_sidebar)
			imgui.DockBuilderDockWindow("Main", dock_main)
			imgui.DockBuilderFinish(dockspace_id)
		}

		if imgui.BeginMainMenuBar() {
			defer imgui.EndMainMenuBar()

			if imgui.BeginMenu("File") {
				defer imgui.EndMenu()

				if imgui.MenuItem("Exit", "Alt+F4") {
					quit = true
				}
			}
		}

		{
			imgui.Begin("Sidebar"); defer imgui.End()
		}

		{
			imgui.Begin("Main"); defer imgui.End()
		}
	}
}
