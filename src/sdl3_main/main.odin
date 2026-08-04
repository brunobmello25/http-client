package sdl3_main

import "core:log"
import sdl "vendor:sdl3"

import clay "../../lib/clay-odin"
import App "../app/"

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

	app_state := App.init()

	running := true
	for running {
		event: sdl.Event
		for sdl.PollEvent(&event) {
			#partial switch event.type {
			case .QUIT:
				running = false
				break
			}
		}

		render_commands := App.loop(&app_state)

		sdl.SetRenderDrawColor(renderer, 0, 0, 0, 255)
		sdl.RenderClear(renderer)

		sdl.RenderPresent(renderer)

		free_all(context.temp_allocator)
	}
}

clay_sdl3_render :: proc(render_commands: ^clay.ClayArray(clay.RenderCommand)) {
	for i in 0 ..< render_commands.length {
		render_command := clay.RenderCommandArray_Get(render_commands, i)
		bounds := render_command.boundingBox

		switch render_command.commandType {
		case .None:
		case .Rectangle:
			config := render_command.renderData.rectangle
			if config.cornerRadius.topLeft > 0 {}
		}
	}
}
