package app

import "base:runtime"
import "core:encoding/json"
import "core:log"
import "core:os"
import "core:path/filepath"
import "core:slice"
import "core:strings"
import "core:sync/chan"
import "core:thread"

import rl "vendor:raylib"

import clay "../../lib/clay-odin"

Collection_ID :: string

HTTP_Method :: enum {
	GET,
	POST,
	PUT,
	PATCH,
	DELETE,
	HEAD,
	OPTIONS,
}

Tab :: struct {
	col_idx: int,
	fol_idx: int,
	req_idx: int,
}

Input :: struct {
	keyboard:      map[rl.KeyboardKey]struct {
		pressed:          bool,
		down:             bool,
		released:         bool,
		up:               bool,
		pressed_repeated: bool,
	},
	mouse_button:  map[rl.MouseButton]struct {
		pressed:  bool,
		down:     bool,
		released: bool,
		up:       bool,
	},
	chars_pressed: [dynamic]rune,
}

Options :: struct {
	preferred_monitor_index: i32,
}

State :: struct {
	collections_dir:      string,
	data_dir:             string,
	collections:          [dynamic]Collection,
	tabs:                 [dynamic]Tab,
	active_tab_idx:       int,
	method_dropdown_open: bool,
	request_panel_tab:    RequestPanelTab,
	frame_time:           f32,
	input:                Input,
	url_input_focused:    bool,
	url_input_cursor_pos: int,
	options:              Options,
}

MEASURE_TEXT_PROC :: proc "c" (
	text: clay.StringSlice,
	config: ^clay.TextElementConfig,
	userData: rawptr,
) -> clay.Dimensions

MEASURE_TEXT_WIDTH_PROC :: proc(text: string, font_id: u16, font_size: u16) -> f32

measure_text_width_callback: MEASURE_TEXT_WIDTH_PROC

FONT_ID_BODY_16 :: 0

APP_NAME :: "http-client"

@(export)
init :: proc() -> State {
	data_dir := _init_data_dir()


	collections_dir, join_err := filepath.join({data_dir, "collections"}, context.allocator)
	if join_err != nil {
		log.panicf("Failed to join path for collections directory: %v", join_err)
	}
	_ensure_dir(collections_dir)

	collections := _load_collections(collections_dir)
	options := _load_options(data_dir)

	return State {
		data_dir = data_dir,
		collections_dir = collections_dir,
		collections = collections,
		options = options,
	}
}

_init_channels :: proc(state: ^State) {
	jobs_channel, jobs_err := chan.create_buffered(chan.Chan(Request_Job), 64, context.allocator)
	assert(jobs_err == nil)

	results_channel, results_err := chan.create_buffered(
		chan.Chan(Request_Result),
		64,
		context.allocator,
	)
	assert(results_err == nil)
}

@(export)
cleanup :: proc(state: ^State) {
	_ensure_dir(state.collections_dir)
	_ensure_dir(state.data_dir)

	_store_collections(state.collections, state.collections_dir)
	_store_options(&state.options, state.data_dir)

	options_path, join_err := filepath.join({state.data_dir, "options"}, context.allocator)
	if join_err != nil {
		return
	}
}

@(export)
loop :: proc(state: ^State) -> clay.ClayArray(clay.RenderCommand) {
	populate_mock_data(state)

	if state.input.keyboard[.D].pressed && state.input.keyboard[.LEFT_ALT].down {
		clay.SetDebugModeEnabled(!clay.IsDebugModeEnabled())
	}

	_handle_close_tab(state)
	_handle_spawn_request(state)

	return draw_app(state)
}

@(export)
set_contexts :: proc(
	clayctx: ^clay.Context,
	measure_text: MEASURE_TEXT_PROC,
	measure_width: MEASURE_TEXT_WIDTH_PROC,
) {
	clay.SetCurrentContext(clayctx)
	clay.SetMeasureTextFunction(measure_text, nil)
	measure_text_width_callback = measure_width // TODO: this should be reverse: measure text should be inside the app, and main should refer to it
}

_store_options :: proc(options: ^Options, dir: string) {
	path, join_err := filepath.join({dir, "options"}, context.allocator)
	if join_err != nil {
		log.warnf("Failed to join path for options file: %v. Skipping saving options", join_err)
		return
	}
	defer delete(path, context.allocator)

	write_err := os.write_entire_file(
		path,
		slice.bytes_from_ptr(options, size_of(type_of(options^))),
	)
	if write_err != nil {
		log.warnf("Failed to write options to file: %v. Skipping saving options", write_err)
		return
	}
}

_store_collections :: proc(collections: [dynamic]Collection, dir: string) {
	for collection in collections {
		contents, marshal_err := json.marshal(collection, {}, context.allocator)
		defer delete(contents, context.allocator)
		if marshal_err != nil {
			log.warnf(
				"Failed to marshal collection %q: %v. Skipping save for this collection",
				collection.name,
				marshal_err,
			)
			continue
		}

		filename, concat_err := strings.concatenate({collection.id, ".json"}, context.allocator)
		defer delete(filename, context.allocator)
		if concat_err != nil {
			log.warnf(
				"Failed to create filename for collection %q: %v. Skipping save for this collection",
				collection.name,
				marshal_err,
			)
			continue
		}

		collection_path, join_err := filepath.join({dir, filename}, context.allocator)
		defer delete(collection_path, context.allocator)
		if join_err != nil {
			log.warnf(
				"Failed to join path for collection %q: %v. Skipping save for this collection",
				collection.name,
				join_err,
			)
			continue
		}

		write_err := os.write_entire_file(collection_path, contents)
		if write_err != nil {
			log.warnf(
				"Failed to write collection %q to file: %v. Skipping save for this collection",
				collection.name,
				write_err,
			)
			continue
		}
	}
}

_handle_spawn_request :: proc(state: ^State) {
	if clay.GetPointerState().state != .PressedThisFrame ||
	   !clay.PointerOver(clay.ID(run_btn_id)) {
		return
	}

	active_request, ok := _get_active_tab_request(state)
	if !ok {
		return
	}

	t := thread.create(run_request)
	if t == nil {
		log.warnf("Failed to create thread for request %q", active_request.name)
		return
	}

	t.data = active_request
	thread.start(t)
}

_handle_close_tab :: proc(state: ^State) {
	if !state.input.keyboard[.LEFT_CONTROL].down || !state.input.keyboard[.W].pressed {
		return
	}

	if len(state.tabs) == 0 ||
	   state.active_tab_idx < 0 ||
	   state.active_tab_idx >= len(state.tabs) {
		return
	}

	if state.active_tab_idx != len(state.tabs) - 1 {
		slice.swap(state.tabs[:], state.active_tab_idx, len(state.tabs) - 1)
	}

	state.active_tab_idx = clamp(state.active_tab_idx - 1, 0, len(state.tabs) - 1)

	pop(&state.tabs)
}

_get_active_tab_request :: proc(state: ^State) -> (^Request, bool) {
	if state.active_tab_idx >= len(state.tabs) || state.active_tab_idx < 0 {
		return nil, false
	}
	active_tab := state.tabs[state.active_tab_idx]

	if active_tab.col_idx >= len(state.collections) || active_tab.col_idx < 0 {
		return nil, false
	}
	active_collection := state.collections[active_tab.col_idx]


	if active_tab.fol_idx >= len(active_collection.folders) || active_tab.fol_idx < 0 {
		return nil, false
	}
	active_folder := active_collection.folders[active_tab.fol_idx]

	if active_tab.req_idx >= len(active_folder.requests) || active_tab.req_idx < 0 {
		return nil, false
	}
	active_request := &active_folder.requests[active_tab.req_idx]

	return active_request, true
}


_ensure_dir :: proc(path: string) {
	if os.exists(path) {
		return
	}

	err := os.make_directory_all(path)
	if err != nil {
		log.panicf("Failed to create directory at %q: %v", path, err)
	}
}

_init_data_dir :: proc() -> string {
	datadir, datadir_err := os.user_data_dir(context.allocator)
	if datadir_err != nil {
		log.panicf("Failed to get user data directory: %v", datadir_err)
	}

	app_dir, join_err := filepath.join({datadir, APP_NAME}, context.allocator)
	if join_err != nil {
		log.panicf("Failed to join path for app data directory: %v", join_err)
	}

	_ensure_dir(app_dir)

	return app_dir
}

_load_options :: proc(data_dir: string) -> Options {
	path, join_err := filepath.join({data_dir, "options"}, context.allocator)
	if join_err != nil {
		return {}
	}
	defer delete(path, context.allocator)

	handle, open_err := os.open(path, {.Read})
	if open_err != nil {
		return {}
	}
	defer os.close(handle)

	contents, read_err := os.read_entire_file(path, context.allocator)
	if read_err != nil {
		return {}
	}
	defer delete(contents, context.allocator)

	options := (^Options)(raw_data(contents))
	return options^
}

_load_collections :: proc(collections_dir: string) -> [dynamic]Collection {
	handle, open_err := os.open(collections_dir, {.Read})
	defer os.close(handle)
	if open_err != nil {
		log.panicf("Failed to open collections directory at %q: %v", collections_dir, open_err)
	}

	files, read_err := os.read_directory(handle, 0, context.allocator)
	defer delete(files, context.allocator)
	if read_err != nil {
		log.panicf("Failed to read collections directory at %q: %v", collections_dir, read_err)
	}

	collections := make([dynamic]Collection, len(files), context.allocator)

	for file, index in files {
		contents, read_err := os.read_entire_file(file.fullpath, context.allocator)
		defer delete(contents, context.allocator)

		collection := Collection{}
		if unmarshall_err := json.unmarshal(contents, &collection); unmarshall_err != nil {
			log.warnf(
				"Failed to unmarshal collection from file %q: %v. Skipping",
				file.fullpath,
				unmarshall_err,
			)
			continue
		}

		// reset some runtime fields. TODO: these fields shouldn't even be marshalled. figure out how to ignore them
		for &folder in collection.folders {
			for &request in folder.requests {
				request.loading = false
			}
		}

		collections[index] = collection
	}

	return collections
}
