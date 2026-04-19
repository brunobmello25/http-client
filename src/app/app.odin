package app

import "base:runtime"
import "core:encoding/json"
import "core:log"
import "core:os"
import "core:path/filepath"
import "core:strings"

import clay "../../lib/clay-odin"

Collection_ID :: string

Collection :: struct {
	id:   Collection_ID,
	name: string,
}

State :: struct {
	collections_dir: string,
	collections:     [dynamic]Collection,
	frame_time:      f32,
}

MEASURE_TEXT_PROC :: proc "c" (
	text: clay.StringSlice,
	config: ^clay.TextElementConfig,
	userData: rawptr,
) -> clay.Dimensions

FONT_ID_BODY_16 :: 0

APP_NAME :: "http-client"

@(export)
init :: proc() -> State {
	collections_dir := _make_collections_dir()
	_ensure_collections_dir(collections_dir)

	collections := _load_collections(collections_dir)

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
loop :: proc(state: ^State) -> clay.ClayArray(clay.RenderCommand) {
	{ 	// FIXME: remove this
		if len(state.collections) < 3 {
			// append_elem :: proc(array: ^$T/[dynamic]$E, #no_broadcast arg: E, loc := #caller_location) -> (n: int, err: Allocator_Error) #optional_allocator_error {
			append(&state.collections, Collection{id = "First", name = "First Collection"})
			append(&state.collections, Collection{id = "Second", name = "Second Collection"})
			append(&state.collections, Collection{id = "Third", name = "Third Collection"})
		}
	}

	return draw_app(state)
}

@(export)
set_contexts :: proc(clayctx: ^clay.Context, measure_text: MEASURE_TEXT_PROC) {
	clay.SetCurrentContext(clayctx)
	clay.SetMeasureTextFunction(measure_text, nil)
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

_make_collections_dir :: proc() -> string {
	datadir, datadir_err := os.user_data_dir(context.allocator)
	if datadir_err != nil {
		log.panicf("Failed to get user data directory: %v", datadir_err)
	}

	collections_dir, join_err := filepath.join(
		{datadir, APP_NAME, "collections"},
		context.allocator,
	)
	if join_err != nil {
		log.panicf("Failed to join path for collections directory: %v", join_err)
	}

	return collections_dir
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

		collections[index] = collection
	}

	return collections
}
