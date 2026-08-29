#include "base_project.h"
#include "base_thread_ctx.h"

root_function void BaseMainThreadEntry(void (*entry)(CmdLine *cmdln),
									   u64 argument_count, char **arguments) {
	// 1. main thread context
	TCTX tctx = TCTXAlloc();
	tctx.is_main_thread = 1;
	SetTCTX(&tctx);

	// 2. build str8list for argv
	String8List argslist = {0};
	for (u64 i = 1; i < argument_count; i += 1) {
		Str8ListPush(tctx.scratch_arenas[0], &argslist, Str8C(arguments[i]));
	}

	// 3. parse command CmdLine
	CmdLine cmdln = CmdLineFromStringList(tctx.scratch_arenas[0], argslist);

	// 4. call application entrypoint
	entry(&cmdln);

	// 5. teardown
	TCTXRelease(&tctx);
}
