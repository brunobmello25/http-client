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

u64 CmdLineHashFromString(String8 string);
CmdLine CmdLineFromStringList(Arena *arena, String8List list);
String8List CmdLineOptStrings(CmdLine *cmdline, String8 name);
String8 CmdLineOptString(CmdLine *cmdline, String8 name);
b32 CmdLineOptB32(CmdLine *cmdline, String8 name);
f64 CmdLineOptF64(CmdLine *cmdline, String8 name);
i64 CmdLineOptI64(CmdLine *cmdline, String8 name);

#endif
