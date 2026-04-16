package main

import "base:runtime"
import "core:dynlib"
import "core:log"
import "core:os"
import "core:path/filepath"
import "core:time"
import rl "vendor:raylib"

import app "./app"

import rlimgui "../lib/imgui_impl_raylib"
import imgui "../lib/odin-imgui"

App :: struct {
	init:                  proc(ctx: ^imgui.Context) -> app.State,
	update:                proc(state: ^app.State),
	draw:                  proc(state: ^app.State),
	set_imgui_context:     proc(ctx: ^imgui.Context),
	lib_modification_time: time.Time,
	_lib:                  dynlib.Library,
}
applib := App{}

main :: proc() {
	context.logger = log.create_console_logger()


	rl.SetConfigFlags({.WINDOW_RESIZABLE})
	rl.InitWindow(800, 600, "HTTP Client")
	defer rl.CloseWindow()

	rl.IsKeyDown(.KEY_NULL)

	imgui.CreateContext(nil)
	defer imgui.DestroyContext(nil)

	io := imgui.GetIO()
	io.ConfigFlags |= {.DockingEnable}

	rlimgui.init()
	defer rlimgui.shutdown()

	load_app()
	as := applib.init(imgui.GetCurrentContext())

	for !rl.WindowShouldClose() && !as.should_quit {
		rl.BeginDrawing()
		defer rl.EndDrawing()
		rlimgui.begin()
		defer rlimgui.end()

		rl.ClearBackground(rl.BLACK)

		update_keys_on_state(&as)
		applib.update(&as)
		applib.draw(&as)

		reload_app_if_needed()
	}
}

reload_app_if_needed :: proc() {
	path := get_app_lib_path(context.allocator)
	defer delete(path, context.allocator)

	info, err := os.stat(path, context.allocator)
	defer os.file_info_delete(info, context.allocator)

	if err != nil {
		log.warnf("Failed to stat app library at %q: %v. Hot reloading ignored", path, err)
		return
	}

	if info.modification_time != applib.lib_modification_time {
		log.infof("App library modified at %v. Reloading...", info.modification_time)
		load_app()
	}
}

update_keys_on_state :: proc(state: ^app.State) {
	for key in rl.KeyboardKey {
		state.key_pressed[key] = rl.IsKeyPressed(key)
	}
}

load_app :: proc() {
	path := get_app_lib_path(context.allocator)
	defer delete(path, context.allocator)

	info, err := os.stat(path, context.allocator)
	defer os.file_info_delete(info, context.allocator)
	if err != nil {
		log.panicf("Failed to stat app library at %q", path)
	}
	applib.lib_modification_time = info.modification_time

	count, ok := dynlib.initialize_symbols(&applib, path, "", "_lib")
	if !ok || count != 4 {
		log.panicf("Failed to load all symbols from app library at %q. Loaded: %v", path, count)
	}

	applib.set_imgui_context(imgui.GetCurrentContext())
}


get_app_lib_path :: proc(alloc: runtime.Allocator) -> string {
	base_path :=
		os.get_executable_directory(alloc) or_else log.panicf("Failed to get executable directory")

	when ODIN_OS != .Linux {
		assert(false, "Only Linux is supported for now")
	}

	libname :: "app." + dynlib.LIBRARY_FILE_EXTENSION

	return(
		filepath.join({base_path, libname}, alloc) or_else log.panicf(
			"Failed to construct app library path",
		) \
	)
}
