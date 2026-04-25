package app

import clay "../../lib/clay-odin"

text_input_update_and_render :: proc(
	state: ^State,
	id: string,
	// TODO: this request passed here is pretty bad but works for now
	request: ^Request,
	text: string,
	placeholder: string,
) {
	text := placeholder if text == "" else text
	url_color := text_gray if text == "" else text_white
	is_input_hovered := clay.PointerOver(clay.ID(id))

	horizontal_padding := 10

	if is_input_hovered && state.input.mouse_button[.LEFT].pressed {
		state.url_input_focused = true
		state.url_input_cursor_pos = determine_clicked_cursor_pos(
			state,
			id,
			text,
			horizontal_padding,
		)
	}

	if !is_input_hovered && state.input.mouse_button[.LEFT].pressed {
		state.url_input_focused = false
	}

	if state.url_input_focused && state.input.key_pressed[.ESCAPE] {
		state.url_input_focused = false
	}

	if (state.input.key_pressed[.RIGHT] || state.input.key_pressed_repeated[.RIGHT]) &&
	   state.url_input_cursor_pos < len(text) {
		state.url_input_cursor_pos += 1
	}
	if (state.input.key_pressed[.LEFT] || state.input.key_pressed_repeated[.LEFT]) &&
	   state.url_input_cursor_pos > 0 {
		state.url_input_cursor_pos -= 1
	}

	if state.input.key_pressed[.BACKSPACE] || state.input.key_pressed_repeated[.BACKSPACE] {
		request_backspace_url_char(request, state.url_input_cursor_pos)
		if state.url_input_cursor_pos > 0 {
			state.url_input_cursor_pos -= 1
		}
	}

	for {
		if len(state.input.chars_pressed) == 0 {
			break
		}

		ch := pop(&state.input.chars_pressed)

		if state.url_input_focused {
			request_insert_url_char(request, u8(ch), state.url_input_cursor_pos)
			state.url_input_cursor_pos += 1
		}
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
			if state.url_input_focused {
				data := clay.GetElementData(clay.ID(id))
				min_y := data.boundingBox.y
				max_y := data.boundingBox.y + data.boundingBox.height

				cursor_height := max_y - min_y
				cursor_width := 1

				cursor_x_offset := horizontal_padding
				url_until_cursor := text[:state.url_input_cursor_pos]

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
	state: ^State,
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
