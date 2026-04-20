package app

import clay "../../lib/clay-odin"

bg_dark :: clay.Color{10, 10, 10, 255}
bg_medium :: clay.Color{20, 20, 20, 255}
bg_light :: clay.Color{100, 100, 100, 255}
bg_hover :: clay.Color{45, 45, 45, 255}
text_white :: clay.Color{220, 220, 220, 255}
text_gray :: clay.Color{130, 130, 130, 255}

section_border :: clay.BorderElementConfig {
	color = bg_light,
	width = {2, 2, 2, 2, 2},
}
inner_border :: clay.BorderElementConfig {
	color = bg_light,
	width = {0, 0, 0, 0, 2},
}

_method_color :: proc(method: HTTP_Method) -> clay.Color {
	switch method {
	case .GET:
		return clay.Color{80, 170, 80, 255}
	case .POST:
		return clay.Color{210, 150, 30, 255}
	case .PUT:
		return clay.Color{60, 130, 210, 255}
	case .PATCH:
		return clay.Color{160, 90, 210, 255}
	case .DELETE:
		return clay.Color{210, 70, 70, 255}
	case .HEAD:
		return clay.Color{90, 160, 160, 255}
	case .OPTIONS:
		return clay.Color{110, 110, 170, 255}
	}
	return text_gray
}

_method_label :: proc(method: HTTP_Method) -> string {
	switch method {
	case .GET:
		return "GET"
	case .POST:
		return "POST"
	case .PUT:
		return "PUT"
	case .PATCH:
		return "PATCH"
	case .DELETE:
		return "DEL"
	case .HEAD:
		return "HEAD"
	case .OPTIONS:
		return "OPT"
	}
	return "???"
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
		draw_sidebar(state)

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

draw_sidebar :: proc(state: ^State) {
	ptr := clay.GetPointerState()
	clicked := ptr.state == .PressedThisFrame

	if clay.UI(clay.ID("sidebar"))(
	{
		layout = {
			layoutDirection = .TopToBottom,
			sizing = {width = clay.SizingPercent(.2), height = clay.SizingGrow()},
		},
		clip = {vertical = true},
		backgroundColor = bg_medium,
	},
	) {
		for _, col_i in state.collections {
			_draw_collection(state, col_i, clicked)
		}
	}
}

_draw_collection :: proc(state: ^State, col_i: int, clicked: bool) {
	col := &state.collections[col_i]
	idx := cast(u32)col_i

	hdr_id := clay.ID("col-hdr", idx)
	is_hovered := clay.PointerOver(hdr_id)
	hdr_bg := bg_hover if is_hovered else clay.Color{25, 25, 25, 255}

	if clay.UI(clay.ID("col", idx))(
	{
		layout = {
			layoutDirection = .TopToBottom,
			sizing = {width = clay.SizingGrow(), height = clay.SizingFit()},
		},
		backgroundColor = bg_dark,
	},
	) {
		if clay.UI(hdr_id)(
		{
			backgroundColor = hdr_bg,
			layout = {
				layoutDirection = .LeftToRight,
				sizing = {width = clay.SizingGrow(), height = clay.SizingFixed(34)},
				padding = {left = 10, right = 10, top = 0, bottom = 0},
				childGap = 6,
				childAlignment = {y = .Center},
			},
		},
		) {
			arrow := "v" if col.expanded else ">"
			clay.Text(arrow, {textColor = text_gray, fontId = FONT_ID_BODY_16, fontSize = 12})
			clay.Text(col.name, {textColor = text_white, fontId = FONT_ID_BODY_16, fontSize = 14})
		}

		if clicked && is_hovered {
			col.expanded = !col.expanded
		}

		if col.expanded {
			for _, fol_i in col.folders {
				_draw_folder(state, col_i, fol_i, clicked)
			}
		}
	}
}

_draw_folder :: proc(state: ^State, col_i: int, fol_i: int, clicked: bool) {
	fol := &state.collections[col_i].folders[fol_i]
	combined := cast(u32)(col_i * 1000 + fol_i)

	hdr_id := clay.ID("fol-hdr", combined)
	is_hovered := clay.PointerOver(hdr_id)
	hdr_bg := bg_hover if is_hovered else clay.Color{18, 18, 18, 255}

	if clay.UI(clay.ID("fol", combined))(
	{
		layout = {
			layoutDirection = .TopToBottom,
			sizing = {width = clay.SizingGrow(), height = clay.SizingFit()},
		},
		backgroundColor = bg_dark,
	},
	) {
		if clay.UI(hdr_id)(
		{
			backgroundColor = hdr_bg,
			layout = {
				layoutDirection = .LeftToRight,
				sizing = {width = clay.SizingGrow(), height = clay.SizingFixed(28)},
				padding = {left = 22, right = 10, top = 0, bottom = 0},
				childGap = 6,
				childAlignment = {y = .Center},
			},
		},
		) {
			arrow := "v" if fol.expanded else ">"
			clay.Text(arrow, {textColor = text_gray, fontId = FONT_ID_BODY_16, fontSize = 11})
			clay.Text(fol.name, {textColor = text_white, fontId = FONT_ID_BODY_16, fontSize = 13})
		}

		if clicked && is_hovered {
			fol.expanded = !fol.expanded
		}

		if fol.expanded {
			for _, req_i in fol.requests {
				_draw_request(state, col_i, fol_i, req_i)
			}
		}
	}
}

_draw_request :: proc(state: ^State, col_i: int, fol_i: int, req_i: int) {
	req := &state.collections[col_i].folders[fol_i].requests[req_i]
	combined := cast(u32)(col_i * 100000 + fol_i * 1000 + req_i)

	req_id := clay.ID("req", combined)
	is_hovered := clay.PointerOver(req_id)
	item_bg := bg_hover if is_hovered else bg_dark

	if clay.UI(req_id)(
	{
		backgroundColor = item_bg,
		layout = {
			layoutDirection = .LeftToRight,
			sizing = {width = clay.SizingGrow(), height = clay.SizingFixed(26)},
			padding = {left = 38, right = 10, top = 0, bottom = 0},
			childGap = 8,
			childAlignment = {y = .Center},
		},
	},
	) {
		mcolor := _method_color(req.method)
		clay.Text(_method_label(req.method), {textColor = mcolor, fontId = FONT_ID_BODY_16, fontSize = 11})
		clay.Text(req.name, {textColor = text_white, fontId = FONT_ID_BODY_16, fontSize = 13})
	}
}
