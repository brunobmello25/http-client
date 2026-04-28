package app

import "core:log"
import "core:unicode"

import clay "../../lib/clay-odin"

TextInputStyle :: enum { Full, Cell }

text_input_update_and_render :: proc(
	game_input: ^Input,
	id: string,
	text_buf: ^[dynamic]u8,
	placeholder: string,
	focused: ^bool,
	cursor_pos: ^int,
	disabled: bool = false,
	style: TextInputStyle = .Full,
) {
	is_hovered := clay.PointerOver(clay.ID(id))
	is_cell := style == .Cell

	horizontal_padding := 10

	text_input_process_input(
		game_input,
		id,
		focused,
		is_hovered,
		cursor_pos,
		horizontal_padding,
		text_buf,
	)

	text := string(text_buf[:])

	text = placeholder if text == "" else text
	text_color := text_gray if text == "" else text_white
	text_color = text_gray if disabled else text_color
	draw_cursor := !disabled

	bg_color := bg_input if !is_cell else clay.Color{}
	cursor_color := text_white

	if clay.UI(clay.ID(id))(
	{
		backgroundColor = bg_color,
		cornerRadius = clay.CornerRadiusAll(4) if !is_cell else clay.CornerRadius{},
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
		clay.Text(text, {textColor = text_color, fontId = FONT_ID_BODY_16, fontSize = 22})

		{ 	// cursor
			if focused^ && !disabled {
				data := clay.GetElementData(clay.ID(id))
				min_y := data.boundingBox.y
				max_y := data.boundingBox.y + data.boundingBox.height

				cursor_height := max_y - min_y
				cursor_width := 1

				cursor_x_offset := horizontal_padding
				text_until_cursor := text[:cursor_pos^]

				cursor_x_offset += cast(int)measure_text_width_callback(
					text_until_cursor,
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
					backgroundColor = cursor_color,
				},
				) {

				}
			}
		}
	}
}

text_input_process_input :: proc(
	input: ^Input,
	id: string,
	focused: ^bool,
	hovered: bool,
	cursor_pos: ^int,
	horizontal_padding: int,
	text_buf: ^[dynamic]u8,
) {
	if hovered && input.mouse_button[.LEFT].pressed {
		focused^ = true
		cursor_pos^ = text_input_determine_clicked_cursor_pos(
			id,
			string(text_buf[:]),
			horizontal_padding,
		)
	}

	if !focused^ {
		return
	}

	if input.keyboard[.BACKSPACE].pressed || input.keyboard[.BACKSPACE].pressed_repeated {
		text_input_backspace_char(text_buf, cursor_pos^)
		if cursor_pos^ > 0 {
			cursor_pos^ -= 1
		}
	}

	for {
		if len(input.chars_pressed) == 0 {
			break
		}

		ch := pop(&input.chars_pressed)
		text_input_insert_char(text_buf, u8(ch), cursor_pos^)
		cursor_pos^ += 1
	}

	text := string(text_buf[:])

	if input.keyboard[.HOME].pressed {
		cursor_pos^ = 0
	}

	if input.keyboard[.END].pressed {
		cursor_pos^ = len(text)
	}


	if !hovered && input.mouse_button[.LEFT].pressed {
		focused^ = false
	}

	if focused^ && input.keyboard[.ESCAPE].pressed {
		focused^ = false
	}

	if (input.keyboard[.RIGHT].pressed || input.keyboard[.RIGHT].pressed_repeated) &&
	   cursor_pos^ < len(text) {
		cursor_pos^ += text_input_determine_hop_distance(input, text, cursor_pos^, .Right)
	}
	if (input.keyboard[.LEFT].pressed || input.keyboard[.LEFT].pressed_repeated) &&
	   cursor_pos^ > 0 {
		cursor_pos^ -= text_input_determine_hop_distance(input, text, cursor_pos^, .Left)
	}

}


text_input_determine_hop_distance :: proc(input: ^Input, text: string, cursor_pos: int, dir: enum {
		Left,
		Right,
	}) -> int {
	if !input.keyboard[.LEFT_CONTROL].down {
		return 1
	}

	count := 1
	test_pos := cursor_pos

	if dir == .Left {
		// while
		for (test_pos > 0) && unicode.is_alpha(rune(text[test_pos - 1])) {
			count += 1
			test_pos -= 1
		}

		if cursor_pos - count < 0 {
			count = cursor_pos
		}
	} else if dir == .Right {
		for test_pos < len(text) - 1 && unicode.is_alpha(rune(text[test_pos + 1])) {
			count += 1
			test_pos += 1
		}

		if cursor_pos + count > len(text) {
			count = len(text) - cursor_pos
		}
	}

	return count
}

text_input_determine_clicked_cursor_pos :: proc(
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

text_input_insert_char :: proc(buf: ^[dynamic]u8, char: u8, cursor_pos: int) {
	if cursor_pos < 0 || cursor_pos > len(buf) {
		return
	}

	last := len(buf)
	_, err := append(buf, char)
	if err != nil {
		log.errorf("Failed to append char to text input buffer: %v", err)
		return
	}

	for i := last - 1; i >= cursor_pos; i -= 1 {
		buf[i + 1] = buf[i]
	}
	buf[cursor_pos] = char
}

text_input_backspace_char :: proc(buf: ^[dynamic]u8, cursor_pos: int) {
	if cursor_pos <= 0 || cursor_pos > len(buf) {
		return
	}

	for i := cursor_pos; i < len(buf); i += 1 {
		buf[i - 1] = buf[i]
	}
	pop(buf)
}
