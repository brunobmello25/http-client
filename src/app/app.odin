package app

import imgui "../../lib/odin-imgui"
import rl "vendor:raylib"

State :: struct {
	show_demo:          bool,
	layout_initialized: bool,
	should_quit:        bool,
	key_pressed:        map[rl.KeyboardKey]bool,
}

@(export)
init :: proc() -> State {
	return State{}
}


@(export)
set_imgui_context :: proc(ctx: ^imgui.Context) {
	imgui.SetCurrentContext(ctx)
}

@(export)
update :: proc(state: ^State) {
	if state.key_pressed[.F1] {
		state.show_demo = !state.show_demo
	}
}

@(export)
draw :: proc(state: ^State) {
	if state.show_demo {
		imgui.ShowDemoWindow()
		return
	}

	dockspace_id := imgui.DockSpaceOverViewport(0, nil, {}, nil)

	if !state.layout_initialized {
		_initialize_layout(state, dockspace_id)
	}

	if imgui.BeginMainMenuBar() {
		defer imgui.EndMainMenuBar()

		if imgui.BeginMenu("File") {
			defer imgui.EndMenu()

			if imgui.MenuItem("Exit", "Alt+F4") {
				state.should_quit = true
			}
		}
	}

	{
		imgui.Begin("Sidebar"); defer imgui.End()
	}

	{
		imgui.Begin("Main"); defer imgui.End()
	}
}


_initialize_layout :: proc(state: ^State, dockspace_id: imgui.ID) {
	state.layout_initialized = true

	imgui.DockBuilderRemoveNode(dockspace_id)
	imgui.DockBuilderAddNode(dockspace_id, imgui.DockNodeFlags_DockSpace)
	imgui.DockBuilderSetNodeSize(dockspace_id, imgui.GetMainViewport().Size)

	dock_main: imgui.ID
	dock_sidebar := imgui.DockBuilderSplitNode(dockspace_id, .Left, 0.2, nil, &dock_main)

	imgui.DockBuilderDockWindow("Sidebar", dock_sidebar)
	imgui.DockBuilderDockWindow("Main", dock_main)
	imgui.DockBuilderFinish(dockspace_id)
}
