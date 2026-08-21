#include "base_thread_ctx.h"
#include "base_arena.h"
#include "base_core.h"

per_thread TCTX *tl_tctx = 0;

TCTX TCTXAlloc(void) {
	TCTX tctx = {0};
	for (u64 arena_index = 0; arena_index < ArrayCount(tctx.scratch_arenas);
		 arena_index += 1) {
		tctx.scratch_arenas[arena_index] = ArenaAlloc(MB(1), MB(1));
	}
	return tctx;
}

void TCTXRelease(TCTX *tctx) {
	for (u64 arena_index = 0; arena_index < ArrayCount(tctx->scratch_arenas);
		 arena_index += 1) {
		ArenaRelease(tctx->scratch_arenas[arena_index]);
	}
}

void SetTCTX(TCTX *tctx) { tl_tctx = tctx; }

TCTX *GetTCTX(void) { return tl_tctx; }

b32 IsMainThread(void) {
	TCTX *tctx = GetTCTX();
	return tctx->is_main_thread;
}

Temp ScratchBegin(Arena **conflicts, u64 conflict_count) {
	Temp scratch = {0};
	TCTX *tctx = GetTCTX();
	for (u64 arena_index = 0; arena_index < ArrayCount(tctx->scratch_arenas);
		 arena_index += 1) {

		b32 is_conflicting = 0;

		for (u64 conflict_index = 0; conflict_index < conflict_count;
			 conflict_index += 1) {
			if (conflicts[conflict_index] ==
				tctx->scratch_arenas[arena_index]) {
				is_conflicting = 1;
				break;
			}
		}

		if (is_conflicting == 0) {
			scratch.arena = tctx->scratch_arenas[arena_index];
			scratch.original_offset = scratch.arena->offset;
			break;
		}
	}
	Assert(scratch.arena != 0);
	return scratch;
}
