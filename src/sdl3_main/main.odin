package sdl3_main

import "core:log"
import sdl "vendor:sdl3"

main :: proc() {
	context.logger = log.create_console_logger()

	if !sdl.Init({.VIDEO}) {
		log.fatalf("failed to init sdl subsystem: %s", sdl.GetError())
	}

	window: ^sdl.Window
	renderer: ^sdl.Renderer
	sdl.CreateWindowAndRenderer(
		"HTTP Client",
		1920 / 2,
		1080 / 2,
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

	text_input_buffer := make([dynamic]rune, context.temp_allocator)

	running := true
	for running {
		event: sdl.Event
		for sdl.PollEvent(&event) {
			#partial switch event.type {
			case .QUIT:
				running = false
				break
			case .KEY_DOWN:
				if sdl.isprint(rune(event.key.key)) {
					append(&text_input_buffer, rune(event.key.key))
				}
			}
		}

		free_all(context.temp_allocator)
	}
}
