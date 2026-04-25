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
test_insert_url_rune :: proc(t: ^testing.T) {
	make_url_buf :: proc(s: string) -> [dynamic]u8 {
		buf, err := slice.clone_to_dynamic(transmute([]u8)s)
		return buf
	}

	cases := []Insert_Case {
		{"", 'a', 0, "a"},
		{"a", 'b', 0, "ba"},
		{"a", 'b', 1, "ab"},
		{"ab", 'c', 1, "acb"},
		{"abc", 'd', 0, "dabc"},
		{"abc", 'd', 3, "abcd"},
		{"hello", '!', 5, "hello!"},
		{"ab", 'x', 2, "abx"},
	}

	for c in cases {
		req := Request {
			url_buf = make_url_buf(c.initial),
		}
		defer delete(req.url_buf)

		insert_url_rune(&req, c.char, c.cursor_pos)

		result := string(req.url_buf[:])
		testing.expect(t, result == c.expected)
	}
}
