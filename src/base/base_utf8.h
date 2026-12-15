#ifndef BASE_UTF8_H
#define BASE_UTF8_H

#include "base/base_core.h"

u64 utf8_encode(u32 codepoint, u8 out[4]);

#endif
