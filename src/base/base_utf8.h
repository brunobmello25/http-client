#ifndef BASE_UTF8_H
#define BASE_UTF8_H

#include "base/base_core.h"
#include "base/base_string.h"

b32 utf8_is_continuation(u8 byte);
b32 utf8_is_boundary(String s, u64 offset);
u64 utf8_encode(u32 codepoint, u8 out[4]);

#endif
