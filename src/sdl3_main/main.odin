package sdl3_main

import "base:runtime"
import "core:log"
import sdl "vendor:sdl3"
import sdlttf "vendor:sdl3/ttf"

import clay "../../lib/clay-odin"
import App "../app/"

our_context: runtime.Context

main :: proc() {
	context.logger = log.create_console_logger()
	our_context = context

	screen_width, screen_height: i32 = 1920 / 2, 1080 / 2

	if !sdl.Init({.VIDEO}) || !sdlttf.Init() {
		log.fatalf("failed to init sdl subsystem: %s", sdl.GetError())
	}

	window: ^sdl.Window
	renderer: ^sdl.Renderer
	sdl.CreateWindowAndRenderer(
		"HTTP Client",
		i32(screen_width),
		i32(screen_height),
		{.RESIZABLE},
		&window,
		&renderer,
	)
	if window == nil || renderer == nil {
		log.fatalf("failed to create window or renderer: %s", sdl.GetError())
	}

	if !sdl.StartTextInput(window) {
		log.fatalf("failed to start text input processing with sdl: %s", sdl.GetError())
	}

	load_fonts(renderer)

	clay_memory_size := clay.MinMemorySize()
	clay_memory := make([^]u8, clay_memory_size)
	clay_arena := clay.CreateArenaWithCapacityAndMemory(uint(clay_memory_size), clay_memory)
	clay_context := clay.Initialize(
		clay_arena,
		{f32(screen_width), f32(screen_height)},
		{handler = clay_error_handler},
	)
	clay.SetMeasureTextFunction(measure_text, nil)

	app_state := App.init()

	running := true
	last_ticks := sdl.GetTicks()

	for running {
		current_ticks := sdl.GetTicks()
		delta_time := f32(current_ticks - last_ticks) / 1000.0
		last_ticks = current_ticks
		app_state.frame_time = delta_time

		event: sdl.Event
		for sdl.PollEvent(&event) {
			#partial switch event.type {
			case .QUIT:
				running = false
				break
			case .WINDOW_RESIZED:
				window_event := event.window
				clay.SetLayoutDimensions({f32(window_event.data1), f32(window_event.data2)})
			}
		}

		render_commands := App.loop(&app_state)

		sdl.SetRenderDrawColor(renderer, 0, 0, 0, 255)
		sdl.RenderClear(renderer)
		clay_sdl3_render(renderer, &render_commands)
		sdl.RenderPresent(renderer)

		free_all(context.temp_allocator)
	}
}

clay_error_handler :: proc "c" (err: clay.ErrorData) {
	context = our_context
	log.panicf("Clay error: %v", err)
}

load_fonts :: proc(renderer: ^sdl.Renderer) {
	font := sdlttf.OpenFont("resources/Quicksand-Semibold.ttf", 16)
	if font == nil {
		log.panicf("failed to load font: %s", sdl.GetError())
	}

	engine := sdlttf.CreateRendererTextEngine(renderer)

	append(&clay_sdl3_fonts, SDL3_Font{fontId = 0, font = font, engine = engine})
}
