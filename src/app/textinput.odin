package app

import "core:strings"

import clay "../../lib/clay-odin"

TextInput :: struct {
	id:          string,
	placeholder: string,
	cursor_pos:  int,
	focused:     bool,
}

init_url_input :: proc() -> TextInput {

	return TextInput {
		id          = strings.clone("url_input"), // TODO: using strings.cone here because having the string allocated in the program static memory makes all references to it break at the first hot reload occurency.
		placeholder = "Enter URL...",
	}
}

// TODO: this function does both update and draw. rename it for something more "componenty"
draw_text_input :: proc(state: ^State, text_input: ^TextInput, active_url: string) {
	text := text_input.placeholder if active_url == "" else active_url
	url_color := text_gray if active_url == "" else text_white

	if clay.PointerOver(clay.ID(text_input.id)) && state.input.mouse_button[.LEFT].pressed {
		text_input.focused = true
	} else if text_input.focused && state.input.key_pressed[.ESCAPE] {
		text_input.focused = false
	}

	if (state.input.key_pressed[.RIGHT] || state.input.key_pressed_repeated[.RIGHT]) &&
	   text_input.cursor_pos < len(active_url) {
		text_input.cursor_pos += 1
	}
	if (state.input.key_pressed[.LEFT] || state.input.key_pressed_repeated[.LEFT]) &&
	   text_input.cursor_pos > 0 {
		text_input.cursor_pos -= 1
	}

	horizontal_padding := 10

	if clay.UI(clay.ID(text_input.id))(
	{
		backgroundColor = bg_input,
		cornerRadius = clay.CornerRadiusAll(4),
		layout = {
			layoutDirection = .LeftToRight,
			// TODO: realmente quero sizing grow pra height aqui?
			sizing = {width = clay.SizingGrow(), height = clay.SizingGrow()},
			padding = {
				left = u16(horizontal_padding),
				right = u16(horizontal_padding),
				top = 0,
				bottom = 0,
			},
			childAlignment = {y = .Center},
		},
	},
	) {
		clay.Text(text, {textColor = url_color, fontId = FONT_ID_BODY_16, fontSize = 22})

		{ 	// cursor
			if text_input.focused {
				data := clay.GetElementData(clay.ID(text_input.id))
				min_y := data.boundingBox.y
				max_y := data.boundingBox.y + data.boundingBox.height

				cursor_height := max_y - min_y
				cursor_width := 1

				cursor_x_offset := 0
				cursor_x_offset += horizontal_padding

				sliced_url := active_url[:text_input.cursor_pos]
				cursor_x_offset += cast(int)measure_text_width_callback(
					sliced_url,
					FONT_ID_BODY_16,
					22,
				) // TODO: bunch of 22 hardcoded. generalize these font configuration parameters
				// ElementDeclaration :: struct {
				// 	layout:          LayoutConfig,
				// 	backgroundColor: Color,
				// 	overlayColor:    Color,
				// 	cornerRadius:    CornerRadius,
				// 	aspectRatio:     AspectRatioElementConfig,
				// 	image:           ImageElementConfig,
				// 	floating:        FloatingElementConfig,
				// 	custom:          CustomElementConfig,
				// 	clip:            ClipElementConfig,
				// 	border:          BorderElementConfig,
				// 	transition:      TransitionElementConfig,
				// 	userData:        rawptr,
				// }
				if clay.UI()(
				{
					layout = {
						sizing = {
							width = clay.SizingFixed(f32(cursor_width)),
							height = clay.SizingFixed(cursor_height),
						},
					},
					floating = {attachTo = .Parent, offset = {f32(cursor_x_offset), 0}},
					backgroundColor = debug_red,
				},
				) {

				}
			}
		}
	}
}
