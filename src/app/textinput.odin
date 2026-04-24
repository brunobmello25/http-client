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

draw_text_input :: proc(input: TextInput, active_url: string) {
	text := input.placeholder if active_url == "" else active_url
	url_color := text_gray if active_url == "" else text_white

	if clay.UI(clay.ID(input.id))(
	{
		backgroundColor = bg_input,
		cornerRadius = clay.CornerRadiusAll(4),
		layout = {
			layoutDirection = .LeftToRight,
			// TODO: realmente quero sizing grow pra height aqui?
			sizing = {width = clay.SizingGrow(), height = clay.SizingGrow()},
			padding = {left = 10, right = 10, top = 0, bottom = 0},
			childAlignment = {y = .Center},
		},
	},
	) {
		clay.Text(text, {textColor = url_color, fontId = FONT_ID_BODY_16, fontSize = 22})

		{ 	// cursor
			if true {
				data := clay.GetElementData(clay.ID(input.id))
				min_y := data.boundingBox.y
				max_y := data.boundingBox.y + data.boundingBox.height
				cursor_height := max_y - min_y
				cursor_width := 1

				temp_x := data.boundingBox.x + 10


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
					floating = {attachTo = .Parent, offset = {0, 0}},
					backgroundColor = debug_red,
				},
				) {

				}
			}
		}
	}


}
