package app

import clay "../../lib/clay-odin"

bg_dark :: clay.Color{10, 10, 10, 255}
bg_light :: clay.Color{100, 100, 100, 255}
header_width :: 0.2
section_border :: clay.BorderElementConfig {
	color = bg_light,
	width = {2, 2, 2, 2, 2},
}
inner_border :: clay.BorderElementConfig {
	color = bg_light,
	width = {0, 0, 0, 0, 2},
}

draw_app :: proc(state: ^State) -> clay.ClayArray(clay.RenderCommand) {
	clay.BeginLayout()

	if clay.UI(clay.ID("app"))(
	{
		backgroundColor = bg_dark,
		border = section_border,
		layout = {
			layoutDirection = .TopToBottom,
			sizing = {width = clay.SizingGrow(), height = clay.SizingGrow()},
		},
	},
	) {
		draw_header()
		draw_main_view(state)
	}

	return clay.EndLayout(state.frame_time)
}

draw_header :: proc() {
	clay.UI(clay.ID("header"))(
	{
		backgroundColor = bg_dark,
		layout = {sizing = {width = clay.SizingGrow(), height = clay.SizingFixed(40)}},
	},
	)
}

draw_main_view :: proc(state: ^State) {
	if clay.UI(clay.ID("mainview"))(
	{
		backgroundColor = bg_dark,
		border = inner_border,
		layout = {
			layoutDirection = .LeftToRight,
			sizing = {width = clay.SizingGrow(), height = clay.SizingGrow()},
		},
	},
	) {
		// sidebar
		if clay.UI(clay.ID("sidebar"))(
		{
			layout = {
				layoutDirection = .TopToBottom,
				sizing = {width = clay.SizingPercent(.2), height = clay.SizingGrow()},
				padding = {10, 10, 10, 10},
				childGap = 10,
			},
			backgroundColor = bg_dark,
		},
		) {
			for collection in state.collections {
				if clay.UI(clay.ID(collection.id))(
				{
					backgroundColor = bg_dark,
					layout = {
						layoutDirection = .TopToBottom,
						sizing = {width = clay.SizingGrow(), height = clay.SizingFit()},
					},
				},
				) {
					clay.Text(
						collection.name,
						{
							textColor = clay.Color{255, 255, 255, 255},
							fontId = FONT_ID_BODY_16,
							fontSize = 24,
						},
					)
				}
			}
		}

		// main content
		if clay.UI(clay.ID("maincontent"))(
		{
			backgroundColor = bg_dark,
			layout = {
				layoutDirection = .TopToBottom,
				sizing = {width = clay.SizingGrow(), height = clay.SizingGrow()},
			},
		},
		) {
		}
	}
}
