package sdl3_main

import clay "../../lib/clay-odin"
import "base:runtime"
import "core:c"
import "core:fmt"
import "core:math"
import sdl "vendor:sdl3"
import ttf "vendor:sdl3/ttf"

SDL3_Font :: struct {
	fontId: u16,
	font:   ^ttf.Font,
	engine: ^ttf.TextEngine,
}

clay_sdl3_fonts := [dynamic]SDL3_Font{}

clay_color_to_sdl :: proc(color: clay.Color) -> sdl.Color {
	return {u8(color.r), u8(color.g), u8(color.b), u8(color.a)}
}

clay_color_to_sdl_f :: proc(color: clay.Color) -> sdl.FColor {
	return {f32(color.r), f32(color.g), f32(color.b), f32(color.a)}
}

measure_text :: proc "c" (
	text: clay.StringSlice,
	config: ^clay.TextElementConfig,
	userData: rawptr,
) -> clay.Dimensions {
	context = runtime.default_context()

	text_str := string(text.chars[:text.length])
	cstr := fmt.ctprintf("%s", text_str)

	w, h: c.int
	ttf.GetStringSize(clay_sdl3_fonts[config.fontId].font, cstr, c.size_t(text.length), &w, &h)

	return {width = f32(w), height = f32(h)}
}

clay_sdl3_render :: proc(
	renderer: ^sdl.Renderer,
	render_commands: ^clay.ClayArray(clay.RenderCommand),
) {
	context = runtime.default_context()

	overlay_colors := make([dynamic]clay.Color, context.temp_allocator)

	for i in 0 ..< render_commands.length {
		render_command := clay.RenderCommandArray_Get(render_commands, i)
		bounds := render_command.boundingBox

		switch render_command.commandType {
		case .None:
		case .Rectangle:
			config := render_command.renderData.rectangle
			draw_rect(
				renderer,
				bounds.x, bounds.y, bounds.width, bounds.height,
				config.backgroundColor,
			)
		case .Border:
			config := render_command.renderData.border
			// Left
			if config.width.left > 0 {
				draw_rect(
					renderer,
					bounds.x,
					bounds.y + config.cornerRadius.topLeft,
					f32(config.width.left),
					bounds.height - config.cornerRadius.topLeft - config.cornerRadius.bottomLeft,
					config.color,
				)
			}
			// Right
			if config.width.right > 0 {
				draw_rect(
					renderer,
					bounds.x + bounds.width - f32(config.width.right),
					bounds.y + config.cornerRadius.topRight,
					f32(config.width.right),
					bounds.height - config.cornerRadius.topRight - config.cornerRadius.bottomRight,
					config.color,
				)
			}
			// Top
			if config.width.top > 0 {
				draw_rect(
					renderer,
					bounds.x + config.cornerRadius.topLeft,
					bounds.y,
					bounds.width - config.cornerRadius.topLeft - config.cornerRadius.topRight,
					f32(config.width.top),
					config.color,
				)
			}
			// Bottom
			if config.width.bottom > 0 {
				draw_rect(
					renderer,
					bounds.x + config.cornerRadius.bottomLeft,
					bounds.y + bounds.height - f32(config.width.bottom),
					bounds.width - config.cornerRadius.bottomLeft - config.cornerRadius.bottomRight,
					f32(config.width.bottom),
					config.color,
				)
			}
		case .Text:
			config := render_command.renderData.text
			text := string(config.stringContents.chars[:config.stringContents.length])
			cstr := fmt.ctprintf("%s", text)

			engine := clay_sdl3_fonts[config.fontId].engine
			font := clay_sdl3_fonts[config.fontId].font

			text_obj := ttf.CreateText(engine, font, cstr, c.size_t(len(text)))
			if text_obj != nil {
				ttf.SetTextColor(
					text_obj,
					u8(config.textColor.r),
					u8(config.textColor.g),
					u8(config.textColor.b),
					u8(config.textColor.a),
				)
				ttf.DrawRendererText(text_obj, bounds.x, bounds.y)
				ttf.DestroyText(text_obj)
			}
		case .Image:
			config := render_command.renderData.image
			tint: clay.Color
			if len(overlay_colors) > 0 {
				tint = overlay_colors[len(overlay_colors) - 1]
			}
			if tint.r == 0 && tint.g == 0 && tint.b == 0 && tint.a == 0 {
				tint = {255, 255, 255, 255}
			}

			texture := (^sdl.Texture)(config.imageData)
			if texture != nil {
				src_rect := sdl.FRect{0, 0, f32(texture.w), f32(texture.h)}
				dst_rect := sdl.FRect{bounds.x, bounds.y, bounds.width, bounds.height}
				tint_sdl := clay_color_to_sdl(tint)
				sdl.SetTextureColorMod(texture, tint_sdl.r, tint_sdl.g, tint_sdl.b)
				sdl.SetTextureAlphaMod(texture, tint_sdl.a)
				sdl.RenderTexture(renderer, texture, &src_rect, &dst_rect)
			}
		case .ScissorStart:
			rect := sdl.Rect{
				x = i32(math.round(bounds.x)),
				y = i32(math.round(bounds.y)),
				w = i32(math.round(bounds.width)),
				h = i32(math.round(bounds.height)),
			}
			sdl.SetRenderClipRect(renderer, &rect)
		case .ScissorEnd:
			sdl.SetRenderClipRect(renderer, nil)
		case .OverlayColorStart:
			config := render_command.renderData.overlayColor
			append(&overlay_colors, config.color)
		case .OverlayColorEnd:
			pop(&overlay_colors)
		case .Custom:
			// Implement custom element rendering here
		}
	}
}

@(private = "file")
draw_rect :: proc(
	renderer: ^sdl.Renderer,
	x, y, w, h: f32,
	color: clay.Color,
) {
	sdl_color := clay_color_to_sdl(color)
	sdl.SetRenderDrawColor(renderer, sdl_color.r, sdl_color.g, sdl_color.b, sdl_color.a)
	rect := sdl.FRect{x, y, w, h}
	sdl.RenderFillRect(renderer, &rect)
}
