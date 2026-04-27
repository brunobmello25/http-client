package app

import "core:slice"
import "core:testing"

Insert_Case :: struct {
	initial:    string,
	char:       u8,
	cursor_pos: int,
	expected:   string,
}


@(test)
test_text_input_insert_char :: proc(t: ^testing.T) {

	cases := []Insert_Case {
		{"", 'a', 0, "a"},
		{"a", 'b', 0, "ba"},
		{"a", 'b', 1, "ab"},
		{"ab", 'c', 1, "acb"},
		{"abc", 'd', 0, "dabc"},
		{"abc", 'd', 3, "abcd"},
		{"hello", '!', 5, "hello!"},
		{"ab", 'x', 2, "abx"},
		{"abc", 'd', -1, "abc"},
		{"abc", 'd', 4, "abc"},
	}

	for c in cases {
		url_buf := make_url_buf(c.initial)
		defer delete(url_buf)

		text_input_insert_char(&url_buf, c.char, c.cursor_pos)

		result := string(url_buf[:])
		testing.expect(t, result == c.expected)
	}
}

Backspace_Case :: struct {
	initial:  string,
	cursor:   int,
	expected: string,
}

@(test)
test_text_input_backspace_char :: proc(t: ^testing.T) {
	cases := []Backspace_Case {
		{"", 0, ""},
		{"a", 0, "a"},
		{"a", 1, ""},
		{"ab", 1, "b"},
		{"abc", 0, "abc"},
		{"abc", 3, "ab"},
		{"hello", 4, "helo"},
		{"ab", 2, "a"},
		{"abc", -1, "abc"},
		{"abc", 4, "abc"},
	}

	for c in cases {
		req := Request {
			url_buf = make_url_buf(c.initial),
		}
		defer delete(req.url_buf)

		text_input_backspace_char(&req.url_buf, c.cursor)

		result := string(req.url_buf[:])
		testing.expect(t, result == c.expected)
	}
}

@(private = "file")
make_url_buf :: proc(s: string) -> [dynamic]u8 {
	buf, err := slice.clone_to_dynamic(transmute([]u8)s)
	return buf
}
