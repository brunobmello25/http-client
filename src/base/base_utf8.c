#include "base_utf8.h"
#include "base/base_core.h"

#define UTF8_CONTINUATION_MASK 0xC0
#define UTF8_CONTINUATION_TAG 0x80

u64 utf8_encode(u32 codepoint, u8 out[4]) {
	// TODO: support proper utf8 here
	Assert(codepoint < 128);

	out[0] = codepoint;
	if(codepoint < 128) return 1;
	else return 0;
}

b32 utf8_is_continuation(u8 byte) {
	return (byte & UTF8_CONTINUATION_MASK) == UTF8_CONTINUATION_TAG;
}

b32 utf8_is_boundary(String s, u64 offset) {
	return offset == s.length || !utf8_is_continuation(s.data[offset]);
}
