package app

import clay "../../lib/clay-odin"

TextInput :: struct {
	id:          string,
	placeholder: string,
}

init_url_input :: proc() -> TextInput {
	return TextInput{id = "url_input", placeholder = "Enter URL..."}
}

draw_text_input :: proc(input: TextInput, active_url: string) {
	text := input.placeholder if active_url == "" else active_url
	url_color := text_gray if active_url == "" else text_white

	if clay.UI(clay.ID("url-bar"))(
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
	}
}
