#include "os_gfx.h"
#include "generated/os_gfx.meta.c"

root_function String8 OS_StringFromKey(OS_Key key) { return os_g_key_string_table[key]; }
