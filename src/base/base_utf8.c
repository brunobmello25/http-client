#include "base_utf8.h"
#include "base/base_core.h"

u64 utf8_encode(u32 codepoint, u8 out[4]) {
	// TODO: support proper utf8 here
	Assert(codepoint < 128);

	out[0] = codepoint;
	if(codepoint < 128) return 1;
	else return 0;
}
