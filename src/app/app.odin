package app

import "base:runtime"
import "core:encoding/json"
import "core:log"
import "core:os"
import "core:path/filepath"
import "core:strings"
import rl "vendor:raylib"

import imgui "../../lib/odin-imgui"

Collection_ID :: string

Collection :: struct {
	id:   Collection_ID,
	name: string,
}

State :: struct {
	show_demo:          bool,
	layout_initialized: bool,
	should_quit:        bool,
	key_pressed:        map[rl.KeyboardKey]bool,
	collections_dir:    string,
	collections:        [dynamic]Collection,
}

APP_NAME :: "http-client"

@(export)
init :: proc() -> State {
	// I hate this so much. I wanted to be able to reassign e`err` in each block without having to declare a new variable for it,
	// but Odin's scoping rules don't allow that. So instead I have to declare `err` once at the top with a union type that encompasses
	// all the possible error types that could be returned by the various functions I call in this function.
	//
	// probably will ditch this at some point. TODO: consider
	err: union #shared_nil {
		os.Error,
		runtime.Allocator_Error,
		json.Unmarshal_Error,
	}

	datadir: string
	datadir, err = os.user_data_dir(context.allocator)
	if err != nil {
		log.panicf("Failed to get user data directory: %v", err)
	}

	collections_dir: string
	collections_dir, err = filepath.join({datadir, APP_NAME, "collections"}, context.allocator)
	if err != nil {
		log.panicf("Failed to join path for collections directory: %v", err)
	}

	_ensure_collections_dir(collections_dir)

	handle: ^os.File
	handle, err = os.open(collections_dir, {.Read})
	if err != nil {
		log.panicf("Failed to open collections directory at %q: %v", collections_dir, err)
	}

	files: []os.File_Info
	files, err = os.read_directory(handle, 0, context.allocator)

	collections := make([dynamic]Collection, len(files), context.allocator)

	for file, index in files {
		contents: []byte
		contents, err = os.read_entire_file(file.fullpath, context.allocator)
		defer delete(contents, context.allocator)

		collection := Collection{}
		if err = json.unmarshal(contents, &collection); err != nil {
			log.warnf(
				"Failed to unmarshal collection from file %q: %v. Skipping",
				file.fullpath,
				err,
			)
			continue
		}

		collections[index] = collection
	}

	return State{collections_dir = collections_dir, collections = collections}
}

@(export)
cleanup :: proc(state: ^State) {
	_ensure_collections_dir(state.collections_dir)

	for collection in state.collections {
		contents, err := json.marshal(collection, {}, context.allocator)
		defer delete(contents, context.allocator)
		if err != nil {
			log.warnf(
				"Failed to marshal collection %q: %v. Skipping save for this collection",
				collection.name,
				err,
			)
			continue
		}

		filename, erra := strings.concatenate({collection.id, ".json"}, context.allocator)
		defer delete(filename, context.allocator)
		if erra != nil {
			log.warnf(
				"Failed to create filename for collection %q: %v. Skipping save for this collection",
				collection.name,
				err,
			)
			continue
		}

		collection_path, err2 := filepath.join(
			{state.collections_dir, filename},
			context.allocator,
		)
		defer delete(collection_path, context.allocator)
		if err2 != nil {
			log.warnf(
				"Failed to join path for collection %q: %v. Skipping save for this collection",
				collection.name,
				err2,
			)
			continue
		}

		err3 := os.write_entire_file(collection_path, contents)
		if err3 != nil {
			log.warnf(
				"Failed to write collection %q to file: %v. Skipping save for this collection",
				collection.name,
				err3,
			)
			continue
		}
	}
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

	{ 	// FIXME: remove this
		if len(state.collections) < 3 {
			// append_elem :: proc(array: ^$T/[dynamic]$E, #no_broadcast arg: E, loc := #caller_location) -> (n: int, err: Allocator_Error) #optional_allocator_error {
			append(&state.collections, Collection{id = "banana", name = "Banana Collection"})
			append(&state.collections, Collection{id = "uva", name = "Uva Collection"})
			append(&state.collections, Collection{id = "pera", name = "Pera Collection"})
		}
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

@(export)
set_contexts :: proc(imgui_ctx: ^imgui.Context) {
	imgui.SetCurrentContext(imgui_ctx)
}


_ensure_collections_dir :: proc(path: string) {
	if os.exists(path) {
		return
	}

	err := os.make_directory_all(path)
	if err != nil {
		log.panicf("Failed to create collections directory at %q: %v", path, err)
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
