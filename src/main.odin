package main

import "base:runtime"
import "core:c"
import "core:dynlib"
import "core:log"
import "core:mem"
import "core:os"
import "core:path/filepath"
import "core:slice"
import "core:time"
import rl "vendor:raylib"

import clay "../lib/clay-odin"
import app "./app"

our_context: runtime.Context

APP_NAME :: "http_client"

App :: struct {
	init:                  proc() -> app.State,
	cleanup:               proc(state: ^app.State),
	loop:                  proc(state: ^app.State) -> clay.ClayArray(clay.RenderCommand),
	set_contexts:          proc(
		clayctx: ^clay.Context,
		measure_text: app.MEASURE_TEXT_PROC,
		measure_width: app.MEASURE_TEXT_WIDTH_PROC,
	),
	lib_modification_time: time.Time,
	_lib:                  dynlib.Library,

	// TODO: this shouldn't be here. It should be passed to the app directly in init, maybe
	clayctx:               ^clay.Context,
}
applib := App{}

Config :: struct {
	preferred_monitor_index: i32,
}

main :: proc() {
	context.logger = log.create_console_logger()
	our_context = context

	rl.SetConfigFlags({.WINDOW_RESIZABLE})
	rl.InitWindow(800, 600, "HTTP Client")
	rl.SetExitKey(.KEY_NULL)

	config := load_config()

	rl.SetWindowMonitor(config.preferred_monitor_index)
	rl.SetTargetFPS(rl.GetMonitorRefreshRate(rl.GetCurrentMonitor()))

	min_memory_size := clay.MinMemorySize()
	memory := make([^]u8, min_memory_size)
	arena := clay.CreateArenaWithCapacityAndMemory(uint(min_memory_size), memory)
	applib.clayctx = clay.Initialize(
		arena,
		{cast(f32)rl.GetScreenWidth(), cast(f32)rl.GetScreenHeight()},
		{handler = clay_error_handler},
	)
	clay.SetMeasureTextFunction(measure_text, nil)

	loadFont(app.FONT_ID_BODY_16, 16, "resources/Quicksand-Semibold.ttf")

	load_app()
	as := applib.init()

	for !rl.WindowShouldClose() {
		defer free_all(context.temp_allocator)
		defer reload_app_if_needed()

		as.frame_time = rl.GetFrameTime()

		clay.SetPointerState(
			transmute(clay.Vector2)rl.GetMousePosition(),
			rl.IsMouseButtonDown(.LEFT),
		)
		wheel := rl.GetMouseWheelMoveV()
		if wheel.x == 0 {
			wheel.x = wheel.y
		}
		clay.UpdateScrollContainers(false, transmute(clay.Vector2)wheel, rl.GetFrameTime())
		clay.SetLayoutDimensions({cast(f32)rl.GetScreenWidth(), cast(f32)rl.GetScreenHeight()})

		get_inputs(&as)
		render_commands := applib.loop(&as)

		rl.BeginDrawing()
		rl.ClearBackground(rl.BLACK)
		clay_raylib_render(&render_commands)
		rl.EndDrawing()

		update_config(&config)
	}

	applib.cleanup(&as)

	save_config(&config)
}

update_config :: proc(config: ^Config) {
	config.preferred_monitor_index = rl.GetCurrentMonitor()
}

get_config_path :: proc() -> (string, string) {
	datadir := os.user_data_dir(context.temp_allocator) or_else "./"
	path :=
		filepath.join(
			{datadir, APP_NAME, "config.bin"},
			context.temp_allocator,
		) or_else "./config.bin"
	return path, datadir
}

save_config :: proc(config: ^Config) {
	path, dir := get_config_path()
	os.mkdir_all(dir)

	data := slice.bytes_from_ptr(config, size_of(type_of(config)))

	err := os.write_entire_file(path, data)
	if err != nil {
		log.warnf("Failed to save config: %v", err)
	}
}

load_config :: proc() -> Config {
	path, dir := get_config_path()
	os.mkdir_all(dir)

	data, read_err := os.read_entire_file(path, context.temp_allocator)
	if read_err != nil {
		return {}
	}

	if len(data) < size_of(Config) {
		log.warnf(
			"Config file has invalid size. Expected %v, got %v. Ignoring config",
			size_of(Config),
			len(data),
		)
		return {}
	}

	config := mem.reinterpret_copy(Config, raw_data(data))
	return config
}

get_inputs :: proc(state: ^app.State) {
	for key, _ in rl.KeyboardKey {
		state.input.keyboard[key] = {
			pressed          = rl.IsKeyPressed(key),
			down             = rl.IsKeyDown(key),
			released         = rl.IsKeyReleased(key),
			up               = rl.IsKeyUp(key),
			pressed_repeated = rl.IsKeyPressedRepeat(key),
		}
	}

	for button, _ in rl.MouseButton {
		state.input.mouse_button[button] = {
			down     = rl.IsMouseButtonDown(button),
			pressed  = rl.IsMouseButtonPressed(button),
			released = rl.IsMouseButtonReleased(button),
			up       = rl.IsMouseButtonUp(button),
		}
	}

	for ch := rl.GetCharPressed(); ch != 0; ch = rl.GetCharPressed() {
		append(&state.input.chars_pressed, ch)
	}
}

clay_error_handler :: proc "c" (err: clay.ErrorData) {
	context = our_context
	log.panicf("Clay error: %v", err)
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

	applib.set_contexts(applib.clayctx, measure_text, measure_text_width)
}


get_app_lib_path :: proc(alloc: runtime.Allocator) -> string {
	base_path :=
		os.get_executable_directory(alloc) or_else log.panicf("Failed to get executable directory")

	when ODIN_OS != .Linux && ODIN_OS != .Windows {
		assert(false, "Only Linux is supported for now")
	}

	libname :: "app." + dynlib.LIBRARY_FILE_EXTENSION

	return(
		filepath.join({base_path, libname}, alloc) or_else log.panicf(
			"Failed to construct app library path",
		) \
	)
}

loadFont :: proc(fontId: u16, fontSize: u16, path: cstring) {
	assign_at(
		&raylib_fonts,
		fontId,
		Raylib_Font {
			font = rl.LoadFontEx(path, cast(i32)fontSize * 2, nil, 0),
			fontId = cast(u16)fontId,
		},
	)
	rl.SetTextureFilter(raylib_fonts[fontId].font.texture, rl.TextureFilter.TRILINEAR)
}

measure_text_width :: proc(text: string, font_id: u16, font_size: u16) -> f32 {
	if len(text) == 0 {
		return 0
	}
	slice := clay.StringSlice {
		length = cast(c.int32_t)len(text),
		chars  = transmute([^]c.char)raw_data(text),
	}
	config := clay.TextElementConfig {
		fontId   = font_id,
		fontSize = font_size,
	}
	dims := measure_text_ascii(slice, &config, nil)
	return dims.width
}
