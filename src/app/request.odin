package app

import "core:thread"
import "core:time"

Request :: struct {
	id:      string,
	name:    string,
	method:  HTTP_Method,
	loading: bool,
	url_buf: [dynamic]u8,
}

Folder :: struct {
	id:       string,
	name:     string,
	requests: [dynamic]Request,
	expanded: bool,
}

Collection :: struct {
	id:       Collection_ID,
	name:     string,
	folders:  [dynamic]Folder,
	expanded: bool,
}

run_request :: proc(t: ^thread.Thread) {
	request := cast(^Request)t.data

	// TODO: mutex on request
	request.loading = true
	defer request.loading = false

	time.sleep(2 * time.Second)
}
