package app

import clay "../../lib/clay-odin"

bg_dark :: clay.Color{10, 10, 10, 255}
bg_light :: clay.Color{100, 100, 100, 255}

header_width :: 0.2

draw_app :: proc(state: ^State) -> clay.ClayArray(clay.RenderCommand) {
	clay.BeginLayout()

	if clay.UI()(
	{
		backgroundColor = bg_dark,
		layout = {
			layoutDirection = .TopToBottom,
			sizing = {width = clay.SizingGrow(), height = clay.SizingGrow()},
		},
	},
	) {
		draw_header()
		draw_main_view()
	}

	return clay.EndLayout(state.frame_time)
}

draw_header :: proc() {
	clay.UI()(
	{
		backgroundColor = bg_light,
		layout = {sizing = {width = clay.SizingGrow(), height = clay.SizingFixed(20)}},
		border = {color = bg_light},
	},
	)
}

draw_main_view :: proc() {
	if clay.UI()(
	{
		backgroundColor = bg_dark,
		border = {color = bg_light, width = {2, 2, 2, 2, 2}},
		layout = {
			layoutDirection = .LeftToRight,
			sizing = {width = clay.SizingGrow(), height = clay.SizingGrow()},
		},
	},
	) {
		// sidebar
		clay.UI()(
		{
			layout = {
				layoutDirection = .TopToBottom,
				sizing = {width = clay.SizingPercent(.2), height = clay.SizingGrow()},
			},
			backgroundColor = {255, 0, 0, 255},
		},
		)

		// main content
		clay.UI()(
		{
			backgroundColor = {0, 0, 255, 255},
			layout = {
				layoutDirection = .TopToBottom,
				sizing = {width = clay.SizingGrow(), height = clay.SizingGrow()},
			},
		},
		)
	}
}
