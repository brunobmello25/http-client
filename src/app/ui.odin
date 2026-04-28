package app

import clay "../../lib/clay-odin"

run_btn_id := "run-btn"
tabs_bar_id := "tabs-bar"

bg_dark :: clay.Color{10, 10, 10, 255}
bg_medium :: clay.Color{20, 20, 20, 255}
bg_light :: clay.Color{100, 100, 100, 255}
bg_hover :: clay.Color{45, 45, 45, 255}
bg_input :: clay.Color{28, 28, 28, 255}
bg_blue :: clay.Color{91, 69, 255, 255}
bg_blue_hover :: clay.Color{111, 89, 255, 255}
text_white :: clay.Color{220, 220, 220, 255}
text_gray :: clay.Color{130, 130, 130, 255}
when ODIN_DEBUG {
	debug_red :: clay.Color{255, 0, 0, 255}
	debug_green :: clay.Color{0, 255, 0, 255}
	debug_blue :: clay.Color{0, 0, 255, 255}
}

section_border :: clay.BorderElementConfig {
	color = bg_light,
	width = {2, 2, 2, 2, 2},
}
inner_border :: clay.BorderElementConfig {
	color = bg_light,
	width = {0, 0, 0, 0, 2},
}
separator_border :: clay.BorderElementConfig {
	color = clay.Color{50, 50, 50, 255},
	width = {0, 0, 0, 1, 0},
}
vseparator_border :: clay.BorderElementConfig {
	color = clay.Color{50, 50, 50, 255},
	width = {0, 1, 0, 0, 0},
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
		draw_main_content(state)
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
		clip = {vertical = true, childOffset = clay.GetScrollOffset()},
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

	hdr_id := clay.ID("col-hdr", idx) // TODO: add an index to collection so that we don't have to use idx here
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
			clay.Text(arrow, {textColor = text_gray, fontId = FONT_ID_BODY_16, fontSize = 22})
			clay.Text(col.name, {textColor = text_white, fontId = FONT_ID_BODY_16, fontSize = 22})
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
			clay.Text(arrow, {textColor = text_gray, fontId = FONT_ID_BODY_16, fontSize = 22})
			clay.Text(fol.name, {textColor = text_white, fontId = FONT_ID_BODY_16, fontSize = 22})
		}

		if clicked && is_hovered {
			fol.expanded = !fol.expanded
		}

		if fol.expanded {
			for _, req_i in fol.requests {
				_draw_request(state, col_i, fol_i, req_i, clicked)
			}
		}
	}
}

_draw_request :: proc(state: ^State, col_i: int, fol_i: int, req_i: int, clicked: bool) {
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
		clay.Text(
			_method_label(req.method),
			{textColor = mcolor, fontId = FONT_ID_BODY_16, fontSize = 22},
		)
		clay.Text(req.name, {textColor = text_white, fontId = FONT_ID_BODY_16, fontSize = 22})
	}

	if clicked && is_hovered {
		existing := -1
		for t, ti in state.tabs {
			if t.col_idx == col_i && t.fol_idx == fol_i && t.req_idx == req_i {
				existing = ti
				break
			}
		}
		if existing >= 0 {
			state.active_tab_idx = existing
		} else {
			append(&state.tabs, Tab{col_idx = col_i, fol_idx = fol_i, req_idx = req_i})
			state.active_tab_idx = len(state.tabs) - 1
		}
	}
}

draw_main_content :: proc(state: ^State) {
	ptr := clay.GetPointerState()
	clicked := ptr.state == .PressedThisFrame

	has_tab := len(state.tabs) > 0 && state.active_tab_idx < len(state.tabs)

	if clay.UI(clay.ID("maincontent"))(
	{
		backgroundColor = bg_dark,
		layout = {
			layoutDirection = .TopToBottom,
			sizing = {width = clay.SizingGrow(), height = clay.SizingGrow()},
		},
	},
	) {
		_draw_tabs(state, clicked)
		if has_tab {
			_draw_request_bar(state, clicked)
			_draw_content_pane(state)
		} else {
			_draw_empty_state()
		}
	}
}

_draw_tabs :: proc(state: ^State, clicked: bool) {
	if clay.UI(clay.ID(tabs_bar_id))(
	{
		backgroundColor = bg_medium,
		border = separator_border,
		clip = {horizontal = true, childOffset = clay.GetScrollOffset()},
		layout = {
			layoutDirection = .LeftToRight,
			sizing = {width = clay.SizingGrow(), height = clay.SizingFit()},
			childAlignment = {y = .Bottom},
			padding = {2, 2, 2, 2},
		},
	},
	) {
		min_tab_height: f32 = 36

		for tab, i in state.tabs {
			req := &state.collections[tab.col_idx].folders[tab.fol_idx].requests[tab.req_idx]
			is_active := i == state.active_tab_idx
			tab_id := clay.ID("tab", cast(u32)i)
			is_hovered := clay.PointerOver(tab_id)

			tab_bg: clay.Color
			if is_active {
				tab_bg = bg_dark
			} else if is_hovered {
				tab_bg = bg_hover
			} else {
				tab_bg = bg_medium
			}


			if clay.UI(tab_id)(
			{
				backgroundColor = tab_bg,
				layout = {
					layoutDirection = .LeftToRight,
					sizing = {
						width = clay.SizingFit(),
						height = clay.SizingGrow({min = min_tab_height}),
					},
					padding = {left = 14, right = 14, top = 0, bottom = 0},
					childGap = 6,
					childAlignment = {y = .Center},
				},
			},
			) {
				mcolor := _method_color(req.method)
				clay.Text(
					_method_label(req.method),
					{textColor = mcolor, fontId = FONT_ID_BODY_16, fontSize = 22},
				)
				name_color := text_white if is_active else text_gray
				clay.Text(
					req.name,
					{textColor = name_color, fontId = FONT_ID_BODY_16, fontSize = 22},
				)
			}

			if clicked && is_hovered {
				state.active_tab_idx = i
			}
		}
	}
}

_draw_request_bar :: proc(state: ^State, clicked: bool) {
	if len(state.tabs) == 0 || state.active_tab_idx >= len(state.tabs) {
		return
	}

	method_btn_id := clay.ID("method-btn")
	is_method_btn_hovered := clay.PointerOver(method_btn_id)
	is_dropdown_hovered := clay.PointerOver(clay.ID("method-dropdown"))
	is_run_button_hovered := clay.PointerOver(clay.ID(run_btn_id))

	tab := state.tabs[state.active_tab_idx]
	active_request := &state.collections[tab.col_idx].folders[tab.fol_idx].requests[tab.req_idx]

	if clicked {
		if is_method_btn_hovered {
			state.method_dropdown_open = !state.method_dropdown_open
		} else if state.method_dropdown_open && !is_dropdown_hovered {
			state.method_dropdown_open = false
		}
	}


	if clay.UI(clay.ID("request-bar"))(
	{
		backgroundColor = bg_medium,
		border = separator_border,
		layout = {
			layoutDirection = .LeftToRight,
			sizing = {width = clay.SizingGrow(), height = clay.SizingFixed(46)},
			padding = clay.PaddingAll(8),
			childGap = 8,
			childAlignment = {y = .Center},
		},
	},
	) {
		method_btn_bg :=
			bg_hover if (is_method_btn_hovered || state.method_dropdown_open) else bg_input
		mcolor := _method_color(active_request.method)

		if clay.UI(method_btn_id)(
		{
			backgroundColor = method_btn_bg,
			cornerRadius = clay.CornerRadiusAll(4),
			layout = {
				layoutDirection = .LeftToRight,
				sizing = {width = clay.SizingFixed(72), height = clay.SizingGrow()},
				childAlignment = {x = .Center, y = .Center},
			},
		},
		) {
			clay.Text(
				_method_label(active_request.method),
				{textColor = mcolor, fontId = FONT_ID_BODY_16, fontSize = 22},
			)
		}

		text_input_update_and_render(
			game_input = &state.input,
			id = "url-input",
			text_buf = &active_request.url_buf,
			placeholder = "Enter URL...",
			focused = &state.url_input_focused,
			cursor_pos = &state.url_input_cursor_pos,
			disabled = active_request.loading,
		)

		// run_btn_color := bg_blue_hover if is_run_button_hovered else bg_blue
		run_btn_color := bg_blue
		if active_request != nil && active_request.loading {
			run_btn_color = debug_red
		} else if is_run_button_hovered && active_request != nil && !active_request.loading {
			run_btn_color = bg_blue_hover
		}

		if clay.UI(clay.ID(run_btn_id))(
		{
			cornerRadius = clay.CornerRadiusAll(4),
			backgroundColor = run_btn_color,
			layout = {padding = {10, 10, 10, 10}},
		},
		) {
			clay.Text("Run", {textColor = text_white, fontId = FONT_ID_BODY_16, fontSize = 22})
		}
	}

	if state.method_dropdown_open && active_request != nil {
		_draw_method_dropdown(state, active_request, method_btn_id, clicked)
	}
}

_draw_method_dropdown :: proc(
	state: ^State,
	req: ^Request,
	btn_id: clay.ElementId,
	clicked: bool,
) {
	methods := [?]HTTP_Method{.GET, .POST, .PUT, .PATCH, .DELETE, .HEAD, .OPTIONS}

	if clay.UI(clay.ID("method-dropdown"))(
	{
		backgroundColor = clay.Color{32, 32, 32, 255},
		border = {color = clay.Color{60, 60, 60, 255}, width = {1, 1, 1, 1, 0}},
		cornerRadius = clay.CornerRadiusAll(4),
		layout = {
			layoutDirection = .TopToBottom,
			sizing = {width = clay.SizingFixed(90), height = clay.SizingFit()},
		},
		floating = {
			attachTo = .ElementWithId,
			parentId = btn_id.id,
			attachment = {element = .LeftTop, parent = .LeftBottom},
			zIndex = 10,
		},
	},
	) {
		for method in methods {
			opt_id := clay.ID("method-opt", cast(u32)method)
			is_hov := clay.PointerOver(opt_id)
			opt_bg := bg_hover if is_hov else clay.Color{32, 32, 32, 255}

			if clay.UI(opt_id)(
			{
				backgroundColor = opt_bg,
				layout = {
					sizing = {width = clay.SizingGrow(), height = clay.SizingFixed(30)},
					padding = {left = 12, right = 12, top = 0, bottom = 0},
					childAlignment = {y = .Center},
				},
			},
			) {
				clay.Text(
					_method_label(method),
					{textColor = _method_color(method), fontId = FONT_ID_BODY_16, fontSize = 22},
				)
			}

			if clicked && is_hov {
				req.method = method
				state.method_dropdown_open = false
			}
		}
	}
}

_draw_empty_state :: proc() {
	if clay.UI(clay.ID("empty-state"))(
	{
		backgroundColor = bg_dark,
		layout = {
			layoutDirection = .TopToBottom,
			sizing = {width = clay.SizingGrow(), height = clay.SizingGrow()},
			childAlignment = {x = .Center, y = .Center},
			childGap = 16,
		},
	},
	) {
		clay.Text(
			"No Request Selected",
			{textColor = text_gray, fontId = FONT_ID_BODY_16, fontSize = 28},
		)
		clay.Text(
			"Select a request from the sidebar to get started",
			{textColor = clay.Color{80, 80, 80, 255}, fontId = FONT_ID_BODY_16, fontSize = 18},
		)
	}
}

_draw_content_pane :: proc(state: ^State) {
	if clay.UI(clay.ID("content-pane"))(
	{
		backgroundColor = bg_dark,
		layout = {
			layoutDirection = .LeftToRight,
			sizing = {width = clay.SizingGrow(), height = clay.SizingGrow()},
		},
	},
	) {
		_draw_request_panel(state)

		if clay.UI(clay.ID("response-panel"))(
		{
			backgroundColor = bg_dark,
			layout = {
				layoutDirection = .TopToBottom,
				sizing = {width = clay.SizingGrow(), height = clay.SizingGrow()},
				childAlignment = {x = .Center, y = .Center},
			},
		},
		) {
			clay.Text("Response", {textColor = text_gray, fontId = FONT_ID_BODY_16, fontSize = 22})
		}
	}
}

_draw_request_panel :: proc(state: ^State) {
	ptr := clay.GetPointerState()
	clicked := ptr.state == .PressedThisFrame

	if clay.UI(clay.ID("request-panel"))(
	{
		backgroundColor = bg_dark,
		border = vseparator_border,
		layout = {
			layoutDirection = .TopToBottom,
			sizing = {width = clay.SizingPercent(0.5), height = clay.SizingGrow()},
		},
	},
	) {
		_draw_request_panel_tabs(state, clicked)

		if len(state.tabs) == 0 || state.active_tab_idx >= len(state.tabs) {
			return
		}
		tab := state.tabs[state.active_tab_idx]
		req := &state.collections[tab.col_idx].folders[tab.fol_idx].requests[tab.req_idx]

		switch state.request_panel_tab {
		case .Headers:
			_draw_headers_tab(state, req, clicked)
		case .Params:
			_draw_params_tab(state, req, clicked)
		case .Body:
			_draw_body_tab()
		}
	}
}

_draw_request_panel_tabs :: proc(state: ^State, clicked: bool) {
	if clay.UI(clay.ID("req-panel-tabs"))(
	{
		backgroundColor = bg_medium,
		border = separator_border,
		layout = {
			layoutDirection = .LeftToRight,
			sizing = {width = clay.SizingGrow(), height = clay.SizingFixed(34)},
			childAlignment = {y = .Bottom},
			padding = {2, 2, 2, 2},
		},
	},
	) {
		tabs := [?]struct {
			tab:   RequestPanelTab,
			label: string,
		}{{.Headers, "Headers"}, {.Params, "Params"}, {.Body, "Body"}}

		for tab_info in tabs {
			is_active := state.request_panel_tab == tab_info.tab
			tab_id := clay.ID("rp-tab", cast(u32)tab_info.tab)
			is_hovered := clay.PointerOver(tab_id)

			tab_bg := bg_dark if is_active else (bg_hover if is_hovered else bg_medium)
			text_color := text_white if is_active else text_gray

			if clay.UI(tab_id)(
			{
				backgroundColor = tab_bg,
				layout = {
					sizing = {width = clay.SizingFit(), height = clay.SizingGrow()},
					padding = {left = 14, right = 14, top = 0, bottom = 0},
					childAlignment = {y = .Center},
				},
			},
			) {
				clay.Text(
					tab_info.label,
					{textColor = text_color, fontId = FONT_ID_BODY_16, fontSize = 22},
				)
			}

			if clicked && is_hovered {
				state.request_panel_tab = tab_info.tab
			}
		}
	}
}

_draw_table_column_labels :: proc() {
	if clay.UI(clay.ID("table-cols"))(
	{
		layout = {
			layoutDirection = .LeftToRight,
			sizing = {width = clay.SizingGrow(), height = clay.SizingFixed(22)},
			padding = {left = 8, right = 8, top = 0, bottom = 0},
			childGap = 0,
			childAlignment = {y = .Center},
		},
		border = separator_border,
	},
	) {
		if clay.UI()(
		{layout = {sizing = {width = clay.SizingGrow(), height = clay.SizingFit()}}},
		) {
			clay.Text("Name", {textColor = text_gray, fontId = FONT_ID_BODY_16, fontSize = 22})
		}
		if clay.UI()(
		{layout = {sizing = {width = clay.SizingGrow(), height = clay.SizingFit()}}},
		) {
			clay.Text("Value", {textColor = text_gray, fontId = FONT_ID_BODY_16, fontSize = 22})
		}
		if clay.UI()(
		{layout = {sizing = {width = clay.SizingFixed(24), height = clay.SizingFit()}}},
		) {}
	}
}

_draw_headers_tab :: proc(state: ^State, req: ^Request, clicked: bool) {
	if len(req.headers) == 0 {
		append(&req.headers, Header{})
	}

	if clay.UI(clay.ID("headers-tab"))(
	{
		layout = {
			layoutDirection = .TopToBottom,
			sizing = {width = clay.SizingGrow(), height = clay.SizingGrow()},
		},
		clip = {vertical = true},
	},
	) {
		_draw_table_column_labels()

		delete_idx := -1
		for _, idx in req.headers {
			_draw_header_row(state, req, idx, clicked, &delete_idx)
		}

		if delete_idx >= 0 {
			unordered_remove(&req.headers, delete_idx)
		}

		if len(req.headers) > 0 {
			last := &req.headers[len(req.headers) - 1]
			if len(last.name_buf) > 0 || len(last.value_buf) > 0 {
				append(&req.headers, Header{})
			}
		}
	}
}

_draw_header_row :: proc(state: ^State, req: ^Request, idx: int, clicked: bool, delete_idx: ^int) {
	hdr := &req.headers[idx]
	row_id := clay.ID("hdr-row", cast(u32)idx)

	if clay.UI(row_id)(
	{
		layout = {
			layoutDirection = .LeftToRight,
			sizing = {width = clay.SizingGrow(), height = clay.SizingFixed(28)},
			childGap = 0,
			childAlignment = {y = .Center},
		},
	},
	) {
		_table_cell_input(
			state,
			"hdr-name",
			cast(u32)idx,
			&hdr.name_buf,
			"Header name",
			&hdr._focused_name,
			&hdr._cursor_name,
		)

		_table_cell_input(
			state,
			"hdr-val",
			cast(u32)idx,
			&hdr.value_buf,
			"Header value",
			&hdr._focused_val,
			&hdr._cursor_val,
		)

		del_id := clay.ID("hdr-del", cast(u32)idx)
		is_del_hovered := clay.PointerOver(del_id)

		if clay.UI(del_id)(
		{
			layout = {
				sizing = {width = clay.SizingFixed(24), height = clay.SizingGrow()},
				childAlignment = {x = .Center, y = .Center},
			},
		},
		) {
			del_color := bg_hover if is_del_hovered else text_gray
			clay.Text("X", {textColor = del_color, fontId = FONT_ID_BODY_16, fontSize = 22})
		}

		if clicked && is_del_hovered {
			delete_idx^ = idx
		}
	}
}

_draw_params_tab :: proc(state: ^State, req: ^Request, clicked: bool) {
	if len(req.params) == 0 {
		append(&req.params, Param{})
	}

	if clay.UI(clay.ID("params-tab"))(
	{
		layout = {
			layoutDirection = .TopToBottom,
			sizing = {width = clay.SizingGrow(), height = clay.SizingGrow()},
		},
		clip = {vertical = true},
	},
	) {
		_draw_table_column_labels()

		delete_idx := -1
		for _, idx in req.params {
			_draw_param_row(state, req, idx, clicked, &delete_idx)
		}

		if delete_idx >= 0 {
			unordered_remove(&req.params, delete_idx)
		}

		if len(req.params) > 0 {
			last := &req.params[len(req.params) - 1]
			if len(last.name_buf) > 0 || len(last.value_buf) > 0 {
				append(&req.params, Param{})
			}
		}
	}
}

_draw_param_row :: proc(state: ^State, req: ^Request, idx: int, clicked: bool, delete_idx: ^int) {
	par := &req.params[idx]
	row_id := clay.ID("par-row", cast(u32)idx)

	if clay.UI(row_id)(
	{
		layout = {
			layoutDirection = .LeftToRight,
			sizing = {width = clay.SizingGrow(), height = clay.SizingFixed(28)},
			childGap = 0,
			childAlignment = {y = .Center},
		},
	},
	) {
		_table_cell_input(
			state,
			"par-name",
			cast(u32)idx,
			&par.name_buf,
			"Param name",
			&par._focused_name,
			&par._cursor_name,
		)

		_table_cell_input(
			state,
			"par-val",
			cast(u32)idx,
			&par.value_buf,
			"Param value",
			&par._focused_val,
			&par._cursor_val,
		)

		del_id := clay.ID("par-del", cast(u32)idx)
		is_del_hovered := clay.PointerOver(del_id)

		if clay.UI(del_id)(
		{
			layout = {
				sizing = {width = clay.SizingFixed(24), height = clay.SizingGrow()},
				childAlignment = {x = .Center, y = .Center},
			},
		},
		) {
			del_color := bg_hover if is_del_hovered else text_gray
			clay.Text("X", {textColor = del_color, fontId = FONT_ID_BODY_16, fontSize = 22})
		}

		if clicked && is_del_hovered {
			delete_idx^ = idx
		}
	}
}

_draw_body_tab :: proc() {
	if clay.UI(clay.ID("body-tab"))(
	{
		layout = {
			layoutDirection = .TopToBottom,
			sizing = {width = clay.SizingGrow(), height = clay.SizingGrow()},
			childAlignment = {x = .Center, y = .Center},
		},
	},
	) {
		clay.Text(
			"Body editor coming soon",
			{textColor = text_gray, fontId = FONT_ID_BODY_16, fontSize = 22},
		)
	}
}

_table_cell_input :: proc(
	state: ^State,
	id_prefix: string,
	idx: u32,
	buf: ^[dynamic]u8,
	placeholder: string,
	focused: ^bool,
	cursor_pos: ^int,
) {
	ptr := clay.GetPointerState()
	id := clay.ID(id_prefix, idx)
	is_hovered := clay.PointerOver(id)

	if is_hovered && ptr.state == .PressedThisFrame {
		focused^ = true
		cursor_pos^ = len(buf)
	} else if !is_hovered && ptr.state == .PressedThisFrame {
		focused^ = false
	}
	if focused^ && state.input.keyboard[.ESCAPE].pressed {
		focused^ = false
	}

	if focused^ {
		_cell_input_process(&state.input, cursor_pos, buf)
	}

	text := string(buf[:])
	show_placeholder := len(buf) == 0
	display_text := placeholder if show_placeholder else text
	text_color := text_gray if show_placeholder else text_white

	if clay.UI(id)(
	{
		layout = {
			sizing = {width = clay.SizingGrow(), height = clay.SizingGrow()},
			padding = {left = 8, right = 8, top = 0, bottom = 0},
			childAlignment = {y = .Center},
		},
	},
	) {
		clay.Text(display_text, {textColor = text_color, fontId = FONT_ID_BODY_16, fontSize = 22})

		if focused^ {
			el_data := clay.GetElementData(id)
			if el_data.found {
				cursor_height := el_data.boundingBox.height
				text_until_cursor := text[:cursor_pos^]
				cursor_x_offset :=
					8 +
					cast(int)measure_text_width_callback(text_until_cursor, FONT_ID_BODY_16, 22)

				if clay.UI()(
				{
					layout = {
						sizing = {
							width = clay.SizingFixed(1),
							height = clay.SizingFixed(cursor_height),
						},
					},
					floating = {attachTo = .Parent, offset = {f32(cursor_x_offset), 0}},
					backgroundColor = text_white,
				},
				) {}
			}
		}
	}
}

_cell_input_process :: proc(input: ^Input, cursor_pos: ^int, buf: ^[dynamic]u8) {
	if input.keyboard[.HOME].pressed {
		cursor_pos^ = 0
	}

	if input.keyboard[.END].pressed {
		cursor_pos^ = len(buf)
	}

	if (input.keyboard[.LEFT].pressed || input.keyboard[.LEFT].pressed_repeated) &&
	   cursor_pos^ > 0 {
		cursor_pos^ -= 1
	}

	if (input.keyboard[.RIGHT].pressed || input.keyboard[.RIGHT].pressed_repeated) &&
	   cursor_pos^ < len(buf) {
		cursor_pos^ += 1
	}

	if input.keyboard[.DELETE].pressed || input.keyboard[.DELETE].pressed_repeated {
		if cursor_pos^ < len(buf) {
			for i := cursor_pos^; i < len(buf) - 1; i += 1 {
				buf[i] = buf[i + 1]
			}
			pop(buf)
		}
	}

	if input.keyboard[.BACKSPACE].pressed || input.keyboard[.BACKSPACE].pressed_repeated {
		text_input_backspace_char(buf, cursor_pos^)
		if cursor_pos^ > 0 {
			cursor_pos^ -= 1
		}
	}

	for {
		if len(input.chars_pressed) == 0 {
			break
		}
		ch := pop(&input.chars_pressed)
		text_input_insert_char(buf, u8(ch), cursor_pos^)
		cursor_pos^ += 1
	}
}
