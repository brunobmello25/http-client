package app

import clay "../../lib/clay-odin"

text_input_update_and_render :: proc(
	game_input: Input,
	id: string,
	// TODO: this input should edit the url directly - handle backspace and character input here. this shouldn't be done outside
	text: string,
	placeholder: string,
	focused: ^bool,
	cursor_pos: ^int,
	disabled: bool = false,
) {
	text := placeholder if text == "" else text
	url_color := text_gray if text == "" else text_white
	url_color = text_gray if disabled else url_color
	is_hovered := clay.PointerOver(clay.ID(id))
	draw_cursor := !disabled

	horizontal_padding := 10

	if is_hovered && game_input.mouse_button[.LEFT].pressed {
		focused^ = true
		cursor_pos^ = determine_clicked_cursor_pos(id, text, horizontal_padding)
	}

	if !is_hovered && game_input.mouse_button[.LEFT].pressed {
		focused^ = false
	}

	if focused^ && game_input.key_pressed[.ESCAPE] {
		focused^ = false
	}

	if (game_input.key_pressed[.RIGHT] || game_input.key_pressed_repeated[.RIGHT]) &&
	   cursor_pos^ < len(text) {
		cursor_pos^ += 1
	}
	if (game_input.key_pressed[.LEFT] || game_input.key_pressed_repeated[.LEFT]) &&
	   cursor_pos^ > 0 {
		cursor_pos^ -= 1
	}

	if clay.UI(clay.ID(id))(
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
			if focused^ && !disabled {
				data := clay.GetElementData(clay.ID(id))
				min_y := data.boundingBox.y
				max_y := data.boundingBox.y + data.boundingBox.height

				cursor_height := max_y - min_y
				cursor_width := 1

				cursor_x_offset := horizontal_padding
				url_until_cursor := text[:cursor_pos^]

				cursor_x_offset += cast(int)measure_text_width_callback(
					url_until_cursor,
					FONT_ID_BODY_16,
					22,
				) // TODO: bunch of 22 hardcoded. generalize these font configuration parameters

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

determine_clicked_cursor_pos :: proc(
	input_id: string,
	current_text: string,
	horizontal_padding: int,
) -> int {
	best_pos := 0

	el_data := clay.GetElementData(clay.ID(input_id))
	if !el_data.found {
		return best_pos
	}

	if !clay.PointerOver(clay.ID(input_id)) {
		return best_pos
	}

	pointer_data := clay.GetPointerState()

	cursor_rel_x := f32(pointer_data.position.x - el_data.boundingBox.x)

	best_dist := max(f32)

	for test_pos in 0 ..< len(current_text) + 1 {
		test_text := current_text[:test_pos]

		width := measure_text_width_callback(test_text, FONT_ID_BODY_16, 22)

		test_rel_x := width + f32(horizontal_padding) + f32(el_data.boundingBox.x)
		dist := abs(test_rel_x - pointer_data.position.x)

		if dist < best_dist {
			best_dist = dist
			best_pos = test_pos
		}
	}

	return best_pos
}
