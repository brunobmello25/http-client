package main

import "core:dynlib"
import "core:log"
import "core:os"
import "core:path/filepath"
import rl "vendor:raylib"

import app "./app"

import rlimgui "../lib/imgui_impl_raylib"
import imgui "../lib/odin-imgui"

App :: struct {
	init:   proc() -> app.State,
	update: proc(state: ^app.State),
	draw:   proc(state: ^app.State),
}
applib := App{}

main :: proc() {
	context.logger = log.create_console_logger()

	load_app()

	rl.SetConfigFlags({.WINDOW_RESIZABLE})
	rl.InitWindow(800, 600, "HTTP Client")
	defer rl.CloseWindow()

	imgui.CreateContext(nil)
	defer imgui.DestroyContext(nil)

	io := imgui.GetIO()
	io.ConfigFlags |= {.DockingEnable}

	rlimgui.init()
	defer rlimgui.shutdown()

	cs := applib.init()

	for !rl.WindowShouldClose() && !cs.should_quit {
		rl.BeginDrawing()
		defer rl.EndDrawing()
		rlimgui.begin()
		defer rlimgui.end()

		rl.ClearBackground(rl.BLACK)

		applib.update(&cs)
		applib.draw(&cs)
	}
}

load_app :: proc() {
	path := get_app_lib_path()

	count :=
		dynlib.initialize_symbols(&applib, path) or_else log.panicf(
			"Failed to load app library from %q: %v",
			path,
			dynlib.last_error(),
		)

	if (count != 3) {
		log.panicf("Failed to load all symbols from app library. Only %v were loaded.", count)
	}
}

get_app_lib_path :: proc() -> string {
	base_path := os.get_current_directory()

	when ODIN_OS != .Linux {
		assert(false, "Only Linux is supported for now")
	}

	libname :: "app." + dynlib.LIBRARY_FILE_EXTENSION

	return filepath.join({base_path, libname})
}
