#ifndef BASE_COMMAND_LINE_H
#define BASE_COMMAND_LINE_H

#include "base_arena.h"
#include "base_string.h"

typedef struct CmdLineOptNode CmdLineOptNode;
struct CmdLineOptNode {
	CmdLineOptNode *next;
	String8 name;
	String8List values;
	String8 value;
};

typedef struct CmdLineOptSlot CmdLineOptSlot;
struct CmdLineOptSlot {
	CmdLineOptNode *first;
	CmdLineOptNode *last;
};

typedef struct CmdLine CmdLine;
struct CmdLine {
	u64 slots_count;
	CmdLineOptSlot *slots;
	String8List inputs;
};

root_function u64 CmdLineHashFromString(String8 string);
root_function CmdLine CmdLineFromStringList(Arena *arena, String8List list);
root_function String8List CmdLineOptStrings(CmdLine *cmdline, String8 name);
root_function String8 CmdLineOptString(CmdLine *cmdline, String8 name);
root_function b32 CmdLineOptB32(CmdLine *cmdline, String8 name);
root_function f64 CmdLineOptF64(CmdLine *cmdline, String8 name);
root_function i64 CmdLineOptI64(CmdLine *cmdline, String8 name);

#endif
