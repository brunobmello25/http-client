package app

import "core:log"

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

request_insert_url_char :: proc(request: ^Request, char: u8, cursor_pos: int) {
	if cursor_pos < 0 || cursor_pos > len(request.url_buf) {
		return
	}

	last := len(request.url_buf)
	_, err := append(&request.url_buf, char)
	if err != nil {
		log.errorf("Failed to append char to url buffer: %v", err)
		return
	}

	for i := last - 1; i >= cursor_pos; i -= 1 {
		request.url_buf[i + 1] = request.url_buf[i]
	}
	request.url_buf[cursor_pos] = char
}

request_backspace_url_char :: proc(request: ^Request, cursor_pos: int) {
	if cursor_pos <= 0 || cursor_pos > len(request.url_buf) {
		return
	}

	for i := cursor_pos; i < len(request.url_buf); i += 1 {
		request.url_buf[i - 1] = request.url_buf[i]
	}
	pop(&request.url_buf)
}
